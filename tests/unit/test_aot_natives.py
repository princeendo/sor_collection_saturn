"""Translated code calling native routines directly (EXP-0047), on synthetic
code bytes: the generator's output, and translated code against the
interpreter's native hook in lockstep in every timing mode."""

from __future__ import annotations

import re
import struct
import subprocess
from pathlib import Path

import pytest

from tools.host_ref.m68k.aot_recomp import (
    generate_aot_c,
    main,
    native_slot_hash,
    read_natives,
)
from tools.host_ref.m68k.native_list import (
    natives_from_table,
    resumes_from_table,
    to_list,
)
from tools.host_ref.m68k.test_points import DEFAULT_LIMIT
from tools.host_ref.m68k.test_points import test_points as find_test_points

REPO_ROOT = Path(__file__).resolve().parents[2]

ENTRY = 0x0400
NATIVE_A = 0x0600  # called by BSR and by JSR d16(PC)
NATIVE_B = 0x0640  # called by JSR abs.L; runs 68000 code on the interpreter
PLAIN_SUB = 0x0680  # an ordinary subroutine
CALLEE = 0x0700  # what NATIVE_B's routine runs
NATIVES = {NATIVE_A: "nat_a", NATIVE_B: "nat_b"}


def _words(words: list[int]) -> bytes:
    return b"".join(struct.pack(">H", w & 0xFFFF) for w in words)


def _rom() -> tuple[bytes, int]:
    """Code calling two native entries in a loop, and the ILLEGAL's address
    that ends it. The loop mixes the calls with work RAM writes, flags read
    after a call (ADDX reads X, Bcc reads Z) and an ordinary BSR."""
    code: list[int] = [
        0x207C,
        0x00FF,
        0x1000,  # MOVEA.L #$FF1000,A0
        0x227C,
        0x0000,
        NATIVE_A,  # MOVEA.L #NATIVE_A,A1
        0x7E28,  # MOVEQ #40,D7
    ]

    def pc() -> int:
        return ENTRY + len(code) * 2

    loop = pc()
    code += [0x5280]  # ADDQ.L #1,D0
    code += [0x6100, (NATIVE_A - (pc() + 2)) & 0xFFFF]  # BSR.W NATIVE_A
    code += [0xD380]  # ADDX.L D0,D1 (reads X the native left)
    code += [0x4EB9, 0x0000, NATIVE_B]  # JSR NATIVE_B (abs.L)
    code += [0x30C1]  # MOVE.W D1,(A0)+
    code += [0x6702]  # BEQ.S +2 (reads Z)
    code += [0x5242]  # ADDQ.W #1,D2
    code += [0x4EBA, (NATIVE_A - (pc() + 2)) & 0xFFFF]  # JSR NATIVE_A(PC)
    code += [0x6100, (PLAIN_SUB - (pc() + 2)) & 0xFFFF]  # BSR.W PLAIN_SUB
    code += [0xE96B]  # LSL.W D4,D3 (variable time)
    code += [0x51CF, (loop - (pc() + 2)) & 0xFFFF]  # DBRA D7,loop
    illegal = pc()
    code += [0x4AFC]  # ILLEGAL
    rom = bytearray(b"\x4e\x71" * 0x1000)
    struct.pack_into(">II", rom, 0, 0x00FFF000, ENTRY)
    rom[ENTRY : ENTRY + len(code) * 2] = _words(code)
    # The 68000 bodies of the native entries (never run while hooked).
    rom[NATIVE_A : NATIVE_A + 4] = _words([0x5483, 0x4E75])  # ADDQ.L #2,D3; RTS
    rom[NATIVE_B : NATIVE_B + 4] = _words([0x5485, 0x4E75])  # ADDQ.L #2,D5; RTS
    rom[PLAIN_SUB : PLAIN_SUB + 4] = _words([0x5685, 0x4E75])  # ADDQ.L #3,D5; RTS
    # CALLEE: ADDQ.L #1,D6; MOVE.L D6,(A0); MOVEQ #5,D3; DBRA D3,* ; RTS
    rom[CALLEE : CALLEE + 12] = _words([0x5286, 0x2086, 0x7605, 0x51CB, 0xFFFE, 0x4E75])
    return bytes(rom), illegal


def test_native_list_reads_the_runtime_table() -> None:
    table = """
    /* { 0x000100u, commented_out }, */
    const m68k_native_entry_t t[] = {
        { 0x020DF4u, sor2_020df4_animate },
        { 0x020D0Eu, sor2_020d0e_build_sprites },
    };
    """
    entries = natives_from_table(table)
    assert entries == [
        (0x020D0E, "sor2_020d0e_build_sprites"),
        (0x020DF4, "sor2_020df4_animate"),
    ]
    assert read_natives(to_list(entries)) == dict(entries)
    with pytest.raises(ValueError):
        natives_from_table("{ 0x10u, a }, { 0x10u, b },")


def test_native_list_matches_the_second_game_table() -> None:
    """The list generated from tools/host_ref/sor2_lifted_seed/sor2/sor2_natives.c
    names every entry of the table once, each declared in sor2.h."""
    native_dir = REPO_ROOT / "tools" / "host_ref" / "sor2_lifted_seed" / "sor2"
    table = (native_dir / "sor2_natives.c").read_text(encoding="utf-8")
    header = (native_dir / "sor2.h").read_text(encoding="utf-8")
    entries = natives_from_table(table)
    assert len(entries) >= 5
    # The rest are resume points (three fields, EXP-0100).
    assert table.count("{ 0x") == len(entries) + len(resumes_from_table(table))
    for addr, symbol in entries:
        assert f"uint32_t {symbol}(m68k_t *cpu);" in header
        assert f"0x{addr:06X}u" in table


def test_generator_calls_natives_directly() -> None:
    rom, _ = _rom()
    plain, _ = generate_aot_c(rom, max_insns=2000)
    assert generate_aot_c(rom, max_insns=2000, natives={})[0] == plain
    assert "AOT_NATIVE_CALL" not in plain and "blk_000600:" in plain
    for timing in ("exact", "bulk", "transfer"):
        c_src, _ = generate_aot_c(rom, max_insns=2000, timing=timing, natives=NATIVES)
        assert "uint32_t nat_a(m68k_t *cpu);" in c_src
        assert "uint32_t nat_b(m68k_t *cpu);" in c_src
        # BSR.W and JSR d16(PC) to A, JSR abs.L to B: called directly with
        # the call's own cycles (18, 18, 20) and continuing after the call
        # (a call site can sit in more than one block).
        loop = ENTRY + 14
        call = r"AOT_NATIVE_CALL\((\w+), (\d+)u, \d+u, 0x([0-9A-F]+)u, 0x[0-9A-F]+u\);"
        sites = set(re.findall(call, c_src))
        assert sites == {
            ("nat_a", "18", f"{loop + 6:08X}"),
            ("nat_b", "20", f"{loop + 14:08X}"),
            ("nat_a", "18", f"{loop + 24:08X}"),
        }
        # No block at a native entry; the ordinary BSR still pushes.
        assert "blk_000600:" not in c_src and "blk_000640:" not in c_src
        assert "blk_000680:" in c_src


def test_dynamic_jsr_tests_its_target() -> None:
    """A JSR through a register or table looks its run-time target up in a
    perfect hash of the native entries and calls the routine when it is one
    (18 cycles for d16(An)), else pushes and jumps as before; static targets
    need no test, and a translation without such a JSR has no table."""
    code = [
        0x227C,
        0x0000,
        NATIVE_A,  # MOVEA.L #A,A1
        0x4E91,  # JSR (A1)
        0x4EA9,
        0x0010,  # JSR 16(A1)
        0x4EB1,
        0x0800,  # JSR 0(A1,D0.L)
        0x4AFC,  # ILLEGAL
    ]
    rom = bytearray(b"\x4e\x71" * 0x1000)
    struct.pack_into(">II", rom, 0, 0x00FFF000, ENTRY)
    rom[ENTRY : ENTRY + len(code) * 2] = _words(code)
    c_src, _ = generate_aot_c(bytes(rom), max_insns=100, natives=NATIVES)
    assert "#define AOT_NAT_SLOT(t)" in c_src
    assert "{ 0x000600u, nat_a }," in c_src and "{ 0x000640u, nat_b }," in c_src
    call = (
        r"AOT_NATIVE_CALL\((i_\w+_jn)->fn, (\d+)u, \d+u, 0x([0-9A-F]+)u, "
        r"i_\w+_jn->pc\);"
    )
    assert set(re.findall(call, c_src)) == {
        ("i_000406_jn", "16", f"{ENTRY + 8:08X}"),
        ("i_000408_jn", "18", f"{ENTRY + 12:08X}"),
        ("i_00040c_jn", "22", f"{ENTRY + 16:08X}"),
    }
    assert "exit_pc = i_000406_jt;" in c_src
    plain, _ = generate_aot_c(bytes(rom), max_insns=100)
    assert "aot_nat_slots" not in plain and "exit_pc = cpu->a[1];" in plain
    rom_static, _ = _rom()
    assert "aot_nat_slots" not in generate_aot_c(rom_static, natives=NATIVES)[0]


def test_native_slot_hash_is_perfect() -> None:
    """The slot hash puts every listed entry in a slot of its own, for the
    second game's table and for larger synthetic sets."""
    table = (
        REPO_ROOT
        / "tools"
        / "host_ref"
        / "sor2_lifted_seed"
        / "sor2"
        / "sor2_natives.c"
    ).read_text(encoding="utf-8")
    sets = [[a for a, _ in natives_from_table(table)]]
    for n in (1, 40, 300):
        sets.append([(0x1234 + 0x2E * i * i) & 0xFFFFFE for i in range(n)])
    for addrs in sets:
        size, expr, slot_of = native_slot_hash(addrs)
        assert len({slot_of(a) for a in addrs}) == len(addrs)
        assert all(0 <= slot_of(a) < size for a in addrs)
        assert "(t)" in expr


def test_cli_natives(tmp_path: Path) -> None:
    rom, _ = _rom()
    rom_bin = tmp_path / "rom.bin"
    rom_bin.write_bytes(rom)
    natives = tmp_path / "natives.txt"
    natives.write_text(to_list(sorted(NATIVES.items())), encoding="utf-8")
    out = tmp_path / "out.c"
    assert main([str(rom_bin), str(out), "--natives", str(natives)]) == 0
    assert "AOT_NATIVE_CALL(nat_b, 20u," in out.read_text(encoding="utf-8")


_HARNESS = r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "md_bus.h"

extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);
uint32_t nat_a(m68k_t *cpu);
uint32_t nat_b(m68k_t *cpu);
static uint8_t g_vram[MD_VRAM_SIZE];

/* m68k_aot_run, counting what translated code runs: instructions, native
 * calls it makes itself. */
static uint64_t g_aot_insns, g_aot_calls;
static uint32_t counted_aot_run(m68k_t *cpu, uint32_t max_cycles) {
    const uint64_t i0 = cpu->instructions, n0 = cpu->native_calls_total;
    const uint32_t ran = m68k_aot_run(cpu, max_cycles);
    g_aot_insns += cpu->instructions - i0;
    g_aot_calls += cpu->native_calls_total - n0;
    return ran;
}
static const uint32_t g_points[] = { POINTS };
static const uint32_t g_npoints = NPOINTS;

/* What each native call saw of the CPU, per run (0 interpreter, 1 translated). */
typedef struct {
    uint64_t cycles, instructions, refresh_at, bulk_base, delay;
    uint32_t pc, bulk_carry, d0, d1;
    uint16_t sr;
} seen_t;
static seen_t g_seen[2][4096];
static uint32_t g_nseen[2];
static int g_side;

static void see(const m68k_t *cpu) {
    seen_t *s = &g_seen[g_side][g_nseen[g_side]++];
    assert(g_nseen[g_side] < 4096u);
    s->cycles = cpu->cycles;
    s->instructions = cpu->instructions;
    s->refresh_at = cpu->refresh_at;
    s->pc = cpu->pc;
    s->sr = cpu->sr;
    s->d0 = cpu->d[0];
    s->d1 = cpu->d[1];
    /* The interpreter's delay count is not kept by exact translated code. */
    s->delay = cpu->timing != M68K_TIMING_EXACT ? cpu->delay_cycles_total : 0u;
    s->bulk_base = cpu->bulk_base;
    s->bulk_carry = cpu->bulk_carry;
}

/* Changes registers and every flag; time depends on D0. With DECLINE it
 * hands every fourth call back to the 68000 routine (native.h's
 * nat_decline): whoever called it must then make the call as the 68000. */
uint32_t nat_a(m68k_t *cpu) {
    see(cpu);
    if (DECLINE && (cpu->d[0] & 3u) == 1u) {
        assert(cpu->native_decline_pc == NATIVE_A_PC);
        cpu->native_declined = true;
        return 0u;
    }
    cpu->d[3] += cpu->d[0] * 3u;
    cpu->sr = (uint16_t)((cpu->sr & 0xFFE0u) | ((cpu->d[0] * 7u) & 0x1Fu));
    return 30u + (cpu->d[0] & 7u) * 26u;
}

/* Runs the 68000 routine at CALLEE on the interpreter (as m68k_call would):
 * its instructions and time land in the CPU, then the routine's own 12. */
uint32_t nat_b(m68k_t *cpu) {
    see(cpu);
    const uint32_t ret = cpu->pc;
    cpu->a[7] -= 4u;
    cpu->bus.write32(cpu->bus.bus_ctx, cpu->a[7], 0x00FFFFF0u);
    cpu->pc = CALLEE_PC;
    while (cpu->pc != 0x00FFFFF0u && !cpu->faulted) (void)m68k_step(cpu);
    cpu->pc = ret;
    see(cpu);
    return 12u;
}

static const m68k_native_entry_t k_natives[] = {
    { NATIVE_A_PC, nat_a },
    { NATIVE_B_PC, nat_b },
};

static void init(const uint8_t *rom, uint32_t size, bool aot, uint32_t carry,
                 md_system_t *sys, uint8_t *wram) {
    md_system_init(sys, wram, g_vram, rom, size, false);
    md_system_set_timing(sys, TIMING_MODE);
    m68k_set_test_points(&sys->cpu, g_points, g_npoints);
    m68k_set_natives(&sys->cpu, k_natives, 2u);
    sys->cpu.bulk_carry = carry;
    if (aot) m68k_set_aot(&sys->cpu, counted_aot_run);
}

int main(int argc, char **argv) {
    (void)argc;
    FILE *fp = fopen(argv[1], "rb");
    assert(fp != NULL);
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    uint8_t *rom = malloc((size_t)sz);
    assert(fread(rom, 1, (size_t)sz, fp) == (size_t)sz);
    fclose(fp);
    /* Translated code runs only on word-aligned work RAM. */
    static _Alignas(16) uint8_t wa[MD_WRAM_SIZE];
    static _Alignas(16) uint8_t wb[MD_WRAM_SIZE];
    md_system_t *a = calloc(1, sizeof(*a));
    md_system_t *b = calloc(1, sizeof(*b));
    static const uint32_t slices[] = { SLICES };
    const uint32_t nslices = sizeof(slices) / sizeof(slices[0]);
    for (uint32_t n = 0; n < CARRIES * nslices; n++) {
        const uint32_t carry = (n / nslices) * 13u % 128u;
        const uint32_t slice = slices[n % nslices];
        g_nseen[0] = g_nseen[1] = 0u;
        init(rom, (uint32_t)sz, false, carry, a, wa);
        init(rom, (uint32_t)sz, true, carry, b, wb);
        for (int i = 0; i < 1000000 && !a->cpu.faulted; i++) {
            g_side = 0;
            m68k_run(&a->cpu, slice);
            g_side = 1;
            m68k_run(&b->cpu, slice);
            assert(a->cpu.cycles == b->cpu.cycles);
            assert(a->cpu.instructions == b->cpu.instructions);
            assert(a->cpu.pc == b->cpu.pc);
            assert(a->cpu.sr == b->cpu.sr);
            assert(a->cpu.native_calls_total == b->cpu.native_calls_total);
            assert(a->cpu.native_declines_total == b->cpu.native_declines_total);
            assert(memcmp(a->cpu.a, b->cpu.a, sizeof(a->cpu.a)) == 0);
            if (a->cpu.timing != (uint8_t)M68K_TIMING_EXACT) {
                assert(a->cpu.delay_cycles_total == b->cpu.delay_cycles_total);
                assert(a->cpu.bulk_carry == b->cpu.bulk_carry);
            } else {
                assert(a->cpu.refresh_at == b->cpu.refresh_at);
            }
        }
        assert(a->cpu.faulted && b->cpu.faulted);
        assert(a->cpu.fault_pc == ILLEGAL_PC && b->cpu.fault_pc == ILLEGAL_PC);
        assert(memcmp(a->cpu.d, b->cpu.d, sizeof(a->cpu.d)) == 0);
        assert(memcmp(a->cpu.a, b->cpu.a, sizeof(a->cpu.a)) == 0);
        assert(memcmp(wa, wb, MD_WRAM_SIZE) == 0);
        if (DECLINE) {
            /* D0 counts 1..41 and A is called twice a pass: 11 passes hand back. */
            assert(a->cpu.native_declines_total == 2u * 11u);
            assert(a->cpu.native_calls_total == 3u * 41u - 2u * 11u);
        } else {
            assert(
                a->cpu.native_calls_total == 3u * 41u
                && a->cpu.native_declines_total == 0u
            );
        }
        /* Every native call saw the same CPU in both runs. */
        assert(g_nseen[0] == g_nseen[1] && g_nseen[0] == 4u * 41u);
        for (uint32_t k = 0; k < g_nseen[0]; k++) {
            const seen_t *x = &g_seen[0][k], *y = &g_seen[1][k];
            assert(x->cycles == y->cycles && x->instructions == y->instructions);
            assert(x->refresh_at == y->refresh_at && x->pc == y->pc && x->sr == y->sr);
            assert(x->d0 == y->d0 && x->d1 == y->d1 && x->delay == y->delay);
            assert(x->bulk_base == y->bulk_base && x->bulk_carry == y->bulk_carry);
        }
    }
    /* Translated code ran and made native calls itself. */
    assert(g_aot_insns > 0u && g_aot_calls > 0u);
    free(a);
    free(b);
    free(rom);
    return 0;
}
"""


@pytest.mark.parametrize("decline", [False, True])
@pytest.mark.parametrize("timing", ["exact", "bulk", "transfer"])
def test_translated_native_calls_match_the_interpreter_hook(
    tmp_path: Path, timing: str, decline: bool
) -> None:
    """The interpreter with the native hook and translated code calling the
    natives directly end every run on the same instruction with the same
    state (cycles, instructions, refresh deadline or settled bulk delay),
    for run lengths that end runs before, at and after the calls, and every
    native call sees the same CPU: time, instruction count, refresh
    deadline, settled delay, PC and registers, also around a routine that
    runs 68000 code on the interpreter from inside the call. With `decline`
    a routine hands some calls back (EXP-0050): both then make the call as
    the 68000 does, pushing the return address and running the routine's
    68000 code as ordinary code."""
    rom, illegal = _rom()
    c_src, _ = generate_aot_c(rom, max_insns=2000, timing=timing, natives=NATIVES)
    points = find_test_points(rom, [], DEFAULT_LIMIT) if timing == "transfer" else []
    slices = [*range(1, 80), 97, 150, 200, 401, 5000, 100000]
    text = (
        _HARNESS.replace("TIMING_MODE", f"M68K_TIMING_{timing.upper()}")
        .replace("CALLEE_PC", f"0x{CALLEE:06X}u")
        .replace("NATIVE_A_PC", f"0x{NATIVE_A:06X}u")
        .replace("NATIVE_B_PC", f"0x{NATIVE_B:06X}u")
        .replace("ILLEGAL_PC", f"0x{illegal:06X}u")
        .replace("CARRIES", "1u" if timing == "exact" else "8u")
        .replace("DECLINE", "1" if decline else "0")
        .replace("NPOINTS", f"{len(points)}u")
        .replace("POINTS", ", ".join(f"0x{p:06X}u" for p in points) or "0u")
        .replace("SLICES", ", ".join(f"{n}u" for n in slices))
    )
    (tmp_path / "harness.c").write_text(text, encoding="utf-8")
    (tmp_path / "aot.c").write_text(c_src, encoding="utf-8")
    (tmp_path / "rom.bin").write_bytes(rom)
    exe = tmp_path / "harness"
    subprocess.run(
        [
            "clang",
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-O2",
            "-DMDRT_IRQ_LOST",
            f"-I{REPO_ROOT / 'tools' / 'host_ref' / 'mdrt'}",
            str(tmp_path / "harness.c"),
            str(tmp_path / "aot.c"),
            str(REPO_ROOT / "tools" / "host_ref" / "mdrt" / "m68k.c"),
            str(REPO_ROOT / "tools" / "host_ref" / "mdrt" / "md_vdp.c"),
            str(REPO_ROOT / "tools" / "host_ref" / "mdrt" / "md_bus.c"),
            str(REPO_ROOT / "tools" / "host_ref" / "mdrt" / "md_dac.c"),
            "-o",
            str(exe),
        ],
        check=True,
    )
    subprocess.run([str(exe), str(tmp_path / "rom.bin")], check=True)


NATIVE_C = 0x06C0  # raises bus requests during the call
NATIVE_F = 0x0720  # faults inside a 68000 subroutine on one call
FAULT_SUB = 0x0740  # MOVEQ #1,D5; ADDQ.L #1,D5; ILLEGAL
HANDLER = 0x0780  # level 4 autovector: ADDQ.L #1,D6; RTE
EVENT_NATIVES = {NATIVE_A: "nat_a", NATIVE_C: "nat_c", NATIVE_F: "nat_f"}


def _base_rom() -> bytearray:
    rom = bytearray(b"\x4e\x71" * 0x1000)
    struct.pack_into(">II", rom, 0, 0x00FFF000, ENTRY)
    struct.pack_into(">I", rom, 0x70, HANDLER)
    for addr in (NATIVE_A, NATIVE_C, NATIVE_F, PLAIN_SUB):
        # The 68000 bodies (never run while hooked) and an ordinary routine.
        rom[addr : addr + 4] = _words([0x5685, 0x4E75])  # ADDQ.L #3,D5; RTS
    rom[FAULT_SUB : FAULT_SUB + 6] = _words([0x7A01, 0x5285, 0x4AFC])
    rom[HANDLER : HANDLER + 4] = _words([0x5286, 0x4E73])
    return rom


def _event_rom() -> tuple[bytes, int]:
    """Indirect calls of every dynamic form (JSR (An), d16(An), d8(An,Xn),
    d8(PC,Xn)) to native entries and to an ordinary routine, mixed with an
    out-of-line bus write (so translated code has published an instruction
    index before the call) and flags read after a call. The routine at
    NATIVE_C ends runs (run_break) and raises interrupt requests (taken at
    level 4; the harness starts with SR $2000) during the call. Returns the
    ROM and the final ILLEGAL's address."""
    code: list[int] = [
        0x207C,
        0x00FF,
        0x1000,  # MOVEA.L #$FF1000,A0
        0x227C,
        0x0000,
        NATIVE_C,  # MOVEA.L #NATIVE_C,A1
        0x247C,
        0x0000,
        0x0100,  # MOVEA.L #$100,A2 (cartridge: out of line)
        0x267C,
        0x0000,
        NATIVE_A - 4,  # MOVEA.L #NATIVE_A-4,A3
        0x287C,
        0x0000,
        PLAIN_SUB,  # MOVEA.L #PLAIN_SUB,A4
        0x2A7C,
        0x0000,
        NATIVE_A,  # MOVEA.L #NATIVE_A,A5
        0x2C7C,
        0x0000,
        0x0000,  # MOVEA.L #(NATIVE_C - table),A6, patched
        0x7800,  # MOVEQ #0,D4
        0x7E28,  # MOVEQ #40,D7
    ]
    a6_at = len(code) - 4

    def pc() -> int:
        return ENTRY + len(code) * 2

    loop = pc()
    code += [0x5280]  # ADDQ.L #1,D0
    code += [0x3480]  # MOVE.W D0,(A2)
    code += [0x4E91]  # JSR (A1)            -> NATIVE_C
    code += [0xD380]  # ADDX.L D0,D1
    code += [0x4EAB, 0x0004]  # JSR 4(A3)   -> NATIVE_A
    code += [0x30C1]  # MOVE.W D1,(A0)+
    code += [0x4EB4, 0x4800]  # JSR 0(A4,D4.L) -> PLAIN_SUB, NATIVE_A in turn
    code += [0xC94D]  # EXG A4,A5
    table = pc() + 2
    code += [0x4EBB, 0xE800]  # JSR 0(PC,A6.L) -> NATIVE_C
    code += [0x51CF, (loop - (pc() + 2)) & 0xFFFF]  # DBRA D7,loop
    illegal = pc()
    code += [0x4AFC]  # ILLEGAL
    offset = (NATIVE_C - table) & 0xFFFFFFFF
    code[a6_at : a6_at + 2] = [offset >> 16, offset & 0xFFFF]
    rom = _base_rom()
    rom[ENTRY : ENTRY + len(code) * 2] = _words(code)
    return bytes(rom), illegal


def _fault_rom(dynamic: bool) -> bytes:
    """A loop calling NATIVE_F as the third instruction of a run, by JSR (A1)
    or BSR.W; the routine faults inside FAULT_SUB on its seventh call."""
    code: list[int] = [
        0x227C,
        0x0000,
        NATIVE_F,  # MOVEA.L #NATIVE_F,A1
        0x7E28,  # MOVEQ #40,D7
    ]

    def pc() -> int:
        return ENTRY + len(code) * 2

    loop = pc()
    code += [0x5280, 0x5281]  # ADDQ.L #1,D0; ADDQ.L #1,D1
    if dynamic:
        code += [0x4E91]  # JSR (A1)
    else:
        code += [0x6100, (NATIVE_F - (pc() + 2)) & 0xFFFF]  # BSR.W NATIVE_F
    code += [0x5282]  # ADDQ.L #1,D2
    code += [0x51CF, (loop - (pc() + 2)) & 0xFFFF]  # DBRA D7,loop
    code += [0x4AFC]  # ILLEGAL (not reached)
    rom = _base_rom()
    rom[ENTRY : ENTRY + len(code) * 2] = _words(code)
    return bytes(rom)


_EVENT_HARNESS = r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "md_bus.h"

extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);
uint32_t nat_a(m68k_t *cpu);
uint32_t nat_c(m68k_t *cpu);
uint32_t nat_f(m68k_t *cpu);
static uint8_t g_vram[MD_VRAM_SIZE];

/* m68k_aot_run, counting what translated code runs: instructions, native
 * calls it makes itself, and faults inside them. */
static uint64_t g_aot_insns, g_aot_calls, g_aot_faults;
static uint32_t counted_aot_run(m68k_t *cpu, uint32_t max_cycles) {
    const uint64_t i0 = cpu->instructions, n0 = cpu->native_calls_total;
    const bool f0 = cpu->faulted;
    const uint32_t ran = m68k_aot_run(cpu, max_cycles);
    g_aot_insns += cpu->instructions - i0;
    g_aot_calls += cpu->native_calls_total - n0;
    g_aot_faults += cpu->faulted && !f0;
    return ran;
}
static const uint32_t g_points[] = { POINTS };
static const uint32_t g_npoints = NPOINTS;

/* What each native call saw of the CPU, per run (0 interpreter, 1 translated). */
typedef struct {
    uint64_t cycles, instructions, refresh_at, irq_request_insns;
    uint32_t pc, d0, d1;
    uint16_t sr;
} seen_t;
static seen_t g_seen[2][4096];
static uint32_t g_nseen[2];
static uint32_t g_calls[2];
static int g_side;

static void see(const m68k_t *cpu) {
    seen_t *s = &g_seen[g_side][g_nseen[g_side]++];
    assert(g_nseen[g_side] < 4096u);
    s->cycles = cpu->cycles;
    s->instructions = cpu->instructions;
    s->refresh_at = cpu->refresh_at;
    s->irq_request_insns = cpu->irq_request_noted ? cpu->irq_request_insns : 0u;
    s->pc = cpu->pc;
    s->sr = cpu->sr;
    s->d0 = cpu->d[0];
    s->d1 = cpu->d[1];
}

uint32_t nat_a(m68k_t *cpu) {
    see(cpu);
    cpu->d[3] += cpu->d[0] * 3u;
    cpu->sr = (uint16_t)((cpu->sr & 0xFFE0u) | ((cpu->d[0] * 7u) & 0x1Fu));
    return 30u + (cpu->d[0] & 7u) * 26u;
}

/* Bus requests during the call: every second call ends the run, every
 * other pair raises an interrupt request (the instruction it notes is the
 * call's). It moves the bus time forward before them (nat_spend in
 * native.h: the hook charges it with the routine's time). It also leaves
 * the CPU marked between test points, as a routine that stepped 68000 code
 * up to a plain instruction would; the call is a test point all the same. */
uint32_t nat_c(m68k_t *cpu) {
    see(cpu);
    const uint32_t k = g_calls[g_side]++;
    cpu->io_cycles += 6u + (k & 7u) * 4u;
    cpu->between_test_points = true;
    if ((k & 1u) != 0u) cpu->run_break = true;
    if ((k & 2u) != 0u) {
        m68k_set_irq(cpu, 4u);
        m68k_irq_check_now(cpu);
    }
    see(cpu);
    return 40u + (k & 3u) * 10u;
}

/* Faults inside a 68000 subroutine on its seventh call. */
uint32_t nat_f(m68k_t *cpu) {
    see(cpu);
    const uint32_t k = g_calls[g_side]++;
    if (k == 6u) {
        const uint32_t t = m68k_call(cpu, FAULT_SUB_PC);
        return cpu->faulted ? 0u : t;
    }
    return 24u + k;
}

static const m68k_native_entry_t k_natives[] = {
    { NATIVE_A_PC, nat_a },
    { NATIVE_C_PC, nat_c },
    { NATIVE_F_PC, nat_f },
};

static void init(const uint8_t *rom, uint32_t size, bool aot, uint32_t carry,
                 md_system_t *sys, uint8_t *wram) {
    md_system_init(sys, wram, g_vram, rom, size, false);
    md_system_set_timing(sys, TIMING_MODE);
    m68k_set_test_points(&sys->cpu, g_points, g_npoints);
    m68k_set_natives(&sys->cpu, k_natives, 3u);
    /* Interrupts enabled; taking one clears its level (no VDP behind it). */
    sys->cpu.sr = 0x2000u;
    sys->cpu.bus.irq_ack = NULL;
    sys->cpu.bus.irq_wait = NULL;
    sys->cpu.bulk_carry = carry;
    if (aot) m68k_set_aot(&sys->cpu, counted_aot_run);
}

int main(int argc, char **argv) {
    (void)argc;
    FILE *fp = fopen(argv[1], "rb");
    assert(fp != NULL);
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    uint8_t *rom = malloc((size_t)sz);
    assert(fread(rom, 1, (size_t)sz, fp) == (size_t)sz);
    fclose(fp);
    /* Translated code runs only on word-aligned work RAM. */
    static _Alignas(16) uint8_t wa[MD_WRAM_SIZE];
    static _Alignas(16) uint8_t wb[MD_WRAM_SIZE];
    md_system_t *a = calloc(1, sizeof(*a));
    md_system_t *b = calloc(1, sizeof(*b));
    static const uint32_t slices[] = { SLICES };
    const uint32_t nslices = sizeof(slices) / sizeof(slices[0]);
    uint64_t breaks = 0u;
    for (uint32_t n = 0; n < CARRIES * nslices; n++) {
        const uint32_t carry = (n / nslices) * 13u % 128u;
        const uint32_t slice = slices[n % nslices];
        g_nseen[0] = g_nseen[1] = 0u;
        g_calls[0] = g_calls[1] = 0u;
        init(rom, (uint32_t)sz, false, carry, a, wa);
        init(rom, (uint32_t)sz, true, carry, b, wb);
        for (int i = 0; i < 1000000 && !a->cpu.faulted; i++) {
            g_side = 0;
            m68k_run(&a->cpu, slice);
            g_side = 1;
            m68k_run(&b->cpu, slice);
            assert(a->cpu.run_break == b->cpu.run_break);
            breaks += a->cpu.run_break;
            /* As the bus does once a run ended for it. */
            a->cpu.run_break = b->cpu.run_break = false;
            assert(a->cpu.cycles == b->cpu.cycles);
            assert(a->cpu.instructions == b->cpu.instructions);
            assert(a->cpu.pc == b->cpu.pc);
            assert(a->cpu.sr == b->cpu.sr);
            assert(a->cpu.d[6] == b->cpu.d[6]);
            assert(a->cpu.faulted == b->cpu.faulted);
            assert(a->cpu.native_calls_total == b->cpu.native_calls_total);
            assert(a->cpu.between_test_points == b->cpu.between_test_points);
            assert(a->cpu.irq_event == b->cpu.irq_event);
            assert(a->cpu.irq_deferred_lost_total == b->cpu.irq_deferred_lost_total);
            if (a->cpu.timing != (uint8_t)M68K_TIMING_EXACT) {
                assert(a->cpu.delay_cycles_total == b->cpu.delay_cycles_total);
                assert(a->cpu.bulk_carry == b->cpu.bulk_carry);
            } else {
                assert(a->cpu.refresh_at == b->cpu.refresh_at);
            }
        }
        assert(a->cpu.faulted && b->cpu.faulted);
        assert(a->cpu.fault_pc == FAULT_PC && b->cpu.fault_pc == FAULT_PC);
        assert(a->cpu.pc == b->cpu.pc);
        assert(memcmp(a->cpu.d, b->cpu.d, sizeof(a->cpu.d)) == 0);
        assert(memcmp(a->cpu.a, b->cpu.a, sizeof(a->cpu.a)) == 0);
        assert(memcmp(wa, wb, MD_WRAM_SIZE) == 0);
        assert(a->cpu.native_calls_total == NATIVE_CALLS);
        assert(a->cpu.d[6] == INTERRUPTS);
        assert(g_nseen[0] == g_nseen[1]);
        for (uint32_t k = 0; k < g_nseen[0]; k++) {
            const seen_t *x = &g_seen[0][k], *y = &g_seen[1][k];
            assert(x->cycles == y->cycles && x->instructions == y->instructions);
            assert(x->refresh_at == y->refresh_at && x->pc == y->pc && x->sr == y->sr);
            assert(x->d0 == y->d0 && x->d1 == y->d1);
            assert(x->irq_request_insns == y->irq_request_insns);
        }
    }
    /* Translated code ran, made native calls itself and saw the faults. */
    assert(g_aot_insns > 0u && g_aot_calls > 0u);
    assert(g_aot_faults >= AOT_FAULTS);
    assert(breaks >= BREAKS);
    free(a);
    free(b);
    free(rom);
    return 0;
}
"""


def _run_event_harness(
    tmp_path: Path, rom: bytes, timing: str, expect: dict[str, int]
) -> None:
    c_src, _ = generate_aot_c(rom, max_insns=2000, timing=timing, natives=EVENT_NATIVES)
    # Every indirect JSR tests its target.
    assert c_src.count("_jn->fn, ") >= expect.pop("DYNAMIC_SITES")
    points = find_test_points(rom, [], DEFAULT_LIMIT) if timing == "transfer" else []
    slices = [*range(1, 80), 97, 150, 200, 401, 5000, 100000]
    text = (
        _EVENT_HARNESS.replace("TIMING_MODE", f"M68K_TIMING_{timing.upper()}")
        .replace("FAULT_SUB_PC", f"0x{FAULT_SUB:06X}u")
        .replace("NATIVE_A_PC", f"0x{NATIVE_A:06X}u")
        .replace("NATIVE_C_PC", f"0x{NATIVE_C:06X}u")
        .replace("NATIVE_F_PC", f"0x{NATIVE_F:06X}u")
        .replace("CARRIES", "1u" if timing == "exact" else "4u")
        .replace("NPOINTS", f"{len(points)}u")
        .replace("POINTS", ", ".join(f"0x{p:06X}u" for p in points) or "0u")
        .replace("SLICES", ", ".join(f"{n}u" for n in slices))
    )
    for key, value in expect.items():
        text = text.replace(key, f"{value}u")
    (tmp_path / "harness.c").write_text(text, encoding="utf-8")
    (tmp_path / "aot.c").write_text(c_src, encoding="utf-8")
    (tmp_path / "rom.bin").write_bytes(rom)
    exe = tmp_path / "harness"
    subprocess.run(
        [
            "clang",
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-O2",
            "-DMDRT_IRQ_LOST",
            f"-I{REPO_ROOT / 'tools' / 'host_ref' / 'mdrt'}",
            str(tmp_path / "harness.c"),
            str(tmp_path / "aot.c"),
            str(REPO_ROOT / "tools" / "host_ref" / "mdrt" / "m68k.c"),
            str(REPO_ROOT / "tools" / "host_ref" / "mdrt" / "md_vdp.c"),
            str(REPO_ROOT / "tools" / "host_ref" / "mdrt" / "md_bus.c"),
            str(REPO_ROOT / "tools" / "host_ref" / "mdrt" / "md_dac.c"),
            "-o",
            str(exe),
        ],
        check=True,
    )
    subprocess.run([str(exe), str(tmp_path / "rom.bin")], check=True)


@pytest.mark.parametrize("timing", ["exact", "bulk", "transfer"])
def test_indirect_native_calls_with_bus_requests_match_the_interpreter(
    tmp_path: Path, timing: str
) -> None:
    """Indirect JSRs reach native routines from translated code as through
    the interpreter's hook, and a routine that moves the bus time forward
    and ends the run or raises an interrupt request during the call leaves
    both in the same state after every run and at every call: the time
    includes the bus time, the run ends after the call, the interrupt is
    taken there, the request notes the call's instruction (transfer timing),
    and the CPU is at a test point."""
    rom, illegal = _event_rom()
    # 41 passes: NATIVE_C twice, NATIVE_A once or twice (61 times).
    expect = {
        "DYNAMIC_SITES": 4,
        "FAULT_PC": illegal,
        "NATIVE_CALLS": 2 * 41 + 61,
        "INTERRUPTS": 40,  # calls 2, 3, 6, 7, ... of 82
        "BREAKS": 41,  # odd calls
        "AOT_FAULTS": 0,
    }
    _run_event_harness(tmp_path, rom, timing, expect)


@pytest.mark.parametrize("dynamic", [False, True])
@pytest.mark.parametrize("timing", ["exact", "bulk", "transfer"])
def test_native_fault_leaves_the_interpreters_pc(
    tmp_path: Path, timing: str, dynamic: bool
) -> None:
    """A native routine that faults (here inside a 68000 subroutine it runs)
    leaves PC, the instruction count and the time where the interpreter's
    hook leaves them, for a direct and an indirect call that ends a run of
    instructions."""
    expect = {
        "DYNAMIC_SITES": 1 if dynamic else 0,
        "FAULT_PC": FAULT_SUB + 4,
        "NATIVE_CALLS": 7,  # the call that faults counts
        "INTERRUPTS": 0,
        "BREAKS": 0,
        "AOT_FAULTS": 20,  # in a translated call for most run lengths
    }
    _run_event_harness(tmp_path, _fault_rom(dynamic), timing, expect)
