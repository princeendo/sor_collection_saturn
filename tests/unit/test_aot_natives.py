"""Translated code calling native routines directly (EXP-0047), on synthetic
code bytes: the generator's output, and translated code against the
interpreter's native hook in lockstep in every timing mode."""

from __future__ import annotations

import re
import struct
import subprocess
from pathlib import Path

import pytest

from tools.m68k.aot_recomp import generate_aot_c, main, read_natives
from tools.m68k.native_list import natives_from_table, to_list
from tools.m68k.test_points import DEFAULT_LIMIT
from tools.m68k.test_points import test_points as find_test_points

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
        0x207C, 0x00FF, 0x1000,  # MOVEA.L #$FF1000,A0
        0x227C, 0x0000, NATIVE_A,  # MOVEA.L #NATIVE_A,A1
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
    assert entries == [(0x020D0E, "sor2_020d0e_build_sprites"), (0x020DF4, "sor2_020df4_animate")]
    assert read_natives(to_list(entries)) == dict(entries)
    with pytest.raises(ValueError):
        natives_from_table("{ 0x10u, a }, { 0x10u, b },")


def test_native_list_matches_the_second_game_table() -> None:
    """The list generated from src/native/sor2/sor2_natives.c names every
    entry of the table once, each declared in sor2.h."""
    native_dir = REPO_ROOT / "src" / "native" / "sor2"
    table = (native_dir / "sor2_natives.c").read_text(encoding="utf-8")
    header = (native_dir / "sor2.h").read_text(encoding="utf-8")
    entries = natives_from_table(table)
    assert len(entries) >= 5
    assert table.count("{ 0x") == len(entries)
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
        sites = set(
            re.findall(r"AOT_NATIVE_CALL\((\w+), (\d+)u, \d+u, 0x([0-9A-F]+)u\);", c_src)
        )
        assert sites == {
            ("nat_a", "18", f"{loop + 6:08X}"),
            ("nat_b", "20", f"{loop + 14:08X}"),
            ("nat_a", "18", f"{loop + 24:08X}"),
        }
        # No block at a native entry; the ordinary BSR still pushes.
        assert "blk_000600:" not in c_src and "blk_000640:" not in c_src
        assert "blk_000680:" in c_src


def test_dynamic_jsr_is_not_a_native_call() -> None:
    """A JSR (An) to a native entry is translated as a plain JSR: only static
    targets are called directly."""
    code = [0x227C, 0x0000, NATIVE_A, 0x4E91, 0x4AFC]  # MOVEA.L #A,A1; JSR (A1)
    rom = bytearray(b"\x4e\x71" * 0x1000)
    struct.pack_into(">II", rom, 0, 0x00FFF000, ENTRY)
    rom[ENTRY : ENTRY + len(code) * 2] = _words(code)
    c_src, _ = generate_aot_c(bytes(rom), max_insns=100, natives=NATIVES)
    assert "AOT_NATIVE_CALL" not in c_src
    assert "exit_pc = cpu->a[1];" in c_src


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

/* Changes registers and every flag; time depends on D0. */
uint32_t nat_a(m68k_t *cpu) {
    see(cpu);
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
    if (aot) m68k_set_aot(&sys->cpu, m68k_aot_run);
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
    static uint8_t wa[MD_WRAM_SIZE], wb[MD_WRAM_SIZE];
    md_system_t *a = calloc(1, sizeof(*a));
    md_system_t *b = calloc(1, sizeof(*b));
    static const uint32_t slices[] = { SLICES };
    const uint32_t nslices = sizeof(slices) / sizeof(slices[0]);
    uint64_t translated = 0u;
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
            const uint64_t before = b->cpu.instructions;
            m68k_run(&b->cpu, slice);
            translated += b->cpu.instructions - before;
            assert(a->cpu.cycles == b->cpu.cycles);
            assert(a->cpu.instructions == b->cpu.instructions);
            assert(a->cpu.pc == b->cpu.pc);
            assert(a->cpu.sr == b->cpu.sr);
            assert(a->cpu.native_calls_total == b->cpu.native_calls_total);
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
        assert(a->cpu.native_calls_total == 3u * 41u);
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
    assert(translated > 0u);
    free(a);
    free(b);
    free(rom);
    return 0;
}
"""


@pytest.mark.parametrize("timing", ["exact", "bulk", "transfer"])
def test_translated_native_calls_match_the_interpreter_hook(
    tmp_path: Path, timing: str
) -> None:
    """The interpreter with the native hook and translated code calling the
    natives directly end every run on the same instruction with the same
    state (cycles, instructions, refresh deadline or settled bulk delay),
    for run lengths that end runs before, at and after the calls, and every
    native call sees the same CPU: time, instruction count, refresh
    deadline, settled delay, PC and registers, also around a routine that
    runs 68000 code on the interpreter from inside the call."""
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
            "clang", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
            "-DMDRT_IRQ_LOST", f"-I{REPO_ROOT / 'src' / 'mdrt'}",
            str(tmp_path / "harness.c"), str(tmp_path / "aot.c"),
            str(REPO_ROOT / "src" / "mdrt" / "m68k.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_vdp.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_bus.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_dac.c"),
            "-o", str(exe),
        ],
        check=True,
    )
    subprocess.run([str(exe), str(tmp_path / "rom.bin")], check=True)
