"""Synthetic unit tests for the static AOT 68000-to-C translator."""

from __future__ import annotations

import struct
import subprocess
from pathlib import Path

from tools.m68k.aot_recomp import RomReader, generate_aot_c

REPO_ROOT = Path(__file__).resolve().parents[2]


def _assemble_words(words: list[int]) -> bytes:
    return b"".join(struct.pack(">H", w & 0xFFFF) for w in words)


def _build_synthetic_rom(entry_pc: int, code_words: list[int]) -> bytes:
    rom = bytearray(b"\x4e\x71" * 0x1000)  # 8 KiB NOP-filled ROM
    struct.pack_into(">II", rom, 0, 0x00FFF000, entry_pc)
    for i, w in enumerate(code_words):
        struct.pack_into(">H", rom, entry_pc + i * 2, w & 0xFFFF)
    return bytes(rom)


def test_aot_matches_interpreter_bit_for_bit(tmp_path: Path) -> None:
    """Compiled AOT blocks and interpreter produce identical CPU/WRAM state."""
    # Routine at 0x0400 exercising arithmetic, logic, shifts, bit ops, MOVEM, DBRA,
    # BSR/RTS, PC-relative jump table, MULU/MULS, and DIVU/TRAP fallback.
    entry = 0x0400
    sub_pc = 0x0500
    trap_pc = 0x0600
    case0_pc = 0x0520
    case1_pc = 0x0540

    # Place vectors: TRAP #0 (vec 32) -> trap_pc
    code: list[int] = [
        # MOVE.L #0x00FF1000, A0
        0x207C,
        0x00FF,
        0x1000,
        # MOVEQ #0x05, D0
        0x7005,
        # loop @ 0x0408: ADDQ.W D1 ; MOVE.W D1, (A0)+ ; ADDQ.W (A0)+ ; DBRA
    ]

    # Let's track exact byte offset while building so branch displacements are exact.
    def cur_pc(words: list[int]) -> int:
        return entry + len(words) * 2

    loop_pc = cur_pc(code)
    code.extend([0x5641, 0x30C1, 0x5058])  # ADDQ.W, MOVE.W, ADDQ.W #8, (A0)+
    dbra_ext_pc = cur_pc(code) + 2
    code.extend([0x51C8, (loop_pc - dbra_ext_pc) & 0xFFFF])  # DBRA D0, loop

    # BSR.W sub_pc
    bsr_ext_pc = cur_pc(code) + 2
    code.extend([0x6100, (sub_pc - bsr_ext_pc) & 0xFFFF])

    # ADDI.L #0x12340000, D2 ; SUBI.W #7, D2 ; CMPI.W #0, D2 ; MULU #3, D2
    code.extend([0x0682, 0x1234, 0x0000])
    code.extend([0x0442, 0x0007])
    code.extend([0x0C42, 0x0000])
    code.extend([0xC4FC, 0x0003])

    # BSET #5, D3 ; BTST #5, D3 ; LSL.L #2, D3 ; ROR.W #1, D3 ; SWAP D3 ; EXT.L D3
    code.extend([0x08C3, 0x0005, 0x0803, 0x0005, 0xE58B, 0xE25B, 0x4843, 0x48C3])

    # MOVEM.L D1-D3/A0, -(A7) ; MOVEM.L (A7)+, D4-D6/A1
    code.extend([0x48E7, 0x7080, 0x4CDF, 0x0270])

    # DIVU.W #5, D2 (forces fallback) + TRAP #0 (fallback) + JMP tab
    code.extend([0x84FC, 0x0005])
    code.extend([0x4E40])  # TRAP #0

    # Jump table dispatch: MOVEQ #2, D0 ; MOVE.W tab(PC, D0.W), D0 ; JMP tab(PC, D0.W)
    code.extend([0x7002])
    mv_pc = cur_pc(code)
    tab_pc = mv_pc + 8
    code.extend(
        [0x303B, 0x0006]
    )  # ext_pc = mv_pc+2; tab = mv_pc+2+6 = mv_pc+8 = tab_pc
    code.extend(
        [0x4EFB, 0x0002]
    )  # ext_pc = mv_pc+6; tab = mv_pc+6+2 = mv_pc+8 = tab_pc
    code.extend([(case0_pc - tab_pc) & 0xFFFF, (case1_pc - tab_pc) & 0xFFFF])

    rom_ba = bytearray(_build_synthetic_rom(entry, code))
    struct.pack_into(">I", rom_ba, 32 * 4, trap_pc)

    # sub_pc @ 0x0500: LEA, MOVE.B, NOT.B, ADDQ.B, ADDQ.W (A2)+, RTS
    sub_words = [
        0x45F9,
        0x00FF,
        0x2000,
        0x14BC,
        0x00FF,
        0x4612,
        0x5212,
        0x505A,
        0x4E75,
    ]
    rom_ba[sub_pc : sub_pc + len(sub_words) * 2] = _assemble_words(sub_words)

    # trap_pc @ 0x0600: ADDQ.L #1, D7 ; RTE
    trap_words = [0x5287, 0x4E73]
    rom_ba[trap_pc : trap_pc + len(trap_words) * 2] = _assemble_words(trap_words)

    # case0 & case1 (verify sign-extended abs.w LEA ($FF40).W, A1 -> 0xFFFFFF40)
    case0_words = [0x7C11, 0x4AFC]  # MOVEQ #0x11, D6 ; ILLEGAL
    case1_words = [0x43F8, 0xFF40, 0x7C22, 0x4AFC]  # LEA $FF40.W, A1 ; MOVEQ ; ILLEGAL
    rom_ba[case0_pc : case0_pc + len(case0_words) * 2] = _assemble_words(case0_words)
    rom_ba[case1_pc : case1_pc + len(case1_words) * 2] = _assemble_words(case1_words)

    rom_bytes = bytes(rom_ba)
    c_src, stats = generate_aot_c(rom_bytes, max_insns=2000)
    assert stats.blocks_compiled >= 5
    assert stats.self_loops >= 1
    assert c_src.count("aot_addq_w_mem") == 1

    aot_c = tmp_path / "aot.c"
    aot_c.write_text(c_src, encoding="utf-8")
    rom_bin = tmp_path / "rom.bin"
    rom_bin.write_bytes(rom_bytes)

    harness_c = tmp_path / "harness.c"
    harness_c.write_text(
        r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "md_bus.h"

extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);

static void run_case(const uint8_t *rom, uint32_t rom_size, bool use_aot,
                     const uint32_t *budgets, size_t nb, md_system_t *out, uint8_t *wram) {
    memset(wram, 0xA5, MD_WRAM_SIZE);
    static uint8_t vram[MD_VRAM_SIZE];
    md_system_init(out, wram, vram, rom, rom_size, false);
    for (size_t i = 0; i < MD_WRAM_SIZE; i++) {
        assert(wram[i] == 0);
    }
    if (use_aot) {
        m68k_set_aot(&out->cpu, m68k_aot_run);
    }
    for (size_t i = 0; i < nb && !out->cpu.faulted; i++) {
        m68k_run(&out->cpu, budgets[i]);
    }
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

    static uint8_t interp_wram[MD_WRAM_SIZE];
    static uint8_t aot_wram[MD_WRAM_SIZE];

    /* Test both a single generous slice and tiny mid-block cycle budgets. */
    const uint32_t slice_big[1] = { 2000u };
    const uint32_t slice_tiny[64] = {
        11u, 7u, 13u, 5u, 19u, 9u, 23u, 17u,
        11u, 7u, 13u, 5u, 19u, 9u, 23u, 17u,
        11u, 7u, 13u, 5u, 19u, 9u, 23u, 17u,
        11u, 7u, 13u, 5u, 19u, 9u, 23u, 17u,
        100u, 100u, 100u, 100u, 100u, 100u, 100u, 100u
    };

    md_system_t *interp = calloc(1, sizeof(*interp));
    md_system_t *aot = calloc(1, sizeof(*aot));

    run_case(rom, (uint32_t)sz, false, slice_big, 1u, interp, interp_wram);
    run_case(rom, (uint32_t)sz, true, slice_big, 1u, aot, aot_wram);
    assert(aot->cpu.faulted && aot->cpu.d[6] == 0x22u && aot->cpu.d[7] == 1u);
    assert(aot->cpu.a[1] == 0xFFFFFF40u);
    assert(memcmp(interp->cpu.d, aot->cpu.d, sizeof(interp->cpu.d)) == 0);
    assert(memcmp(interp->cpu.a, aot->cpu.a, sizeof(interp->cpu.a)) == 0);
    assert(interp->cpu.pc == aot->cpu.pc);
    assert(interp->cpu.sr == aot->cpu.sr);
    assert(interp->cpu.cycles == aot->cpu.cycles);
    assert(interp->cpu.instructions == aot->cpu.instructions);
    assert(memcmp(interp->wram, aot->wram, MD_WRAM_SIZE) == 0);

    run_case(rom, (uint32_t)sz, false, slice_tiny, 40u, interp, interp_wram);
    run_case(rom, (uint32_t)sz, true, slice_tiny, 40u, aot, aot_wram);
    assert(aot->cpu.faulted && aot->cpu.d[6] == 0x22u);
    assert(memcmp(interp->cpu.d, aot->cpu.d, sizeof(interp->cpu.d)) == 0);
    assert(memcmp(interp->cpu.a, aot->cpu.a, sizeof(interp->cpu.a)) == 0);
    assert(interp->cpu.pc == aot->cpu.pc);
    assert(interp->cpu.sr == aot->cpu.sr);
    assert(interp->cpu.cycles == aot->cpu.cycles);
    assert(interp->cpu.instructions == aot->cpu.instructions);
    assert(memcmp(interp->wram, aot->wram, MD_WRAM_SIZE) == 0);

    /* The fallback bus and VDP DMA see the same storage as the CPU fast path. */
    m68k_bus_t *bus = &aot->cpu.bus;
    assert(bus->fast_wram == aot_wram);
    bus->write16(bus->bus_ctx, 0x00E0FFFFu, 0x1234u);
    assert(aot_wram[MD_WRAM_SIZE - 1] == 0x12u && aot_wram[0] == 0x34u);
    assert(bus->read16(bus->bus_ctx, 0x00FFFFFFu) == 0x1234u);
    aot_wram[MD_WRAM_SIZE - 2] = 0x56u;
    assert(aot->vdp.dma_read16(aot->vdp.dma_ctx, 0x00FFFFFEu) == 0x5612u);

    md_system_reset(aot);
    assert(bus->fast_wram == aot_wram);
    for (size_t i = 0; i < MD_WRAM_SIZE; i++) {
        assert(aot_wram[i] == 0);
    }
    assert(aot->vdp.dma_read16(aot->vdp.dma_ctx, 0x00FFFFFEu) == 0);

    free(interp);
    free(aot);
    free(rom);
    return 0;
}
""",
        encoding="utf-8",
    )

    exe = tmp_path / "harness"
    subprocess.run(
        [
            "clang",
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-O2",
            f"-I{REPO_ROOT / 'src' / 'mdrt'}",
            str(harness_c),
            str(aot_c),
            str(REPO_ROOT / "src" / "mdrt" / "m68k.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_vdp.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_bus.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_dac.c"),
            "-o",
            str(exe),
        ],
        check=True,
    )
    subprocess.run([str(exe), str(rom_bin)], check=True)


def test_aot_idle_poll_and_rom_reader_bounds(tmp_path: Path) -> None:
    """AOT stops before WRAM idle-spin loops so idle skip handles them."""
    # TST.B ($FA00).W ; BNE.S -6 at 0x0402 after MOVEQ #1, D0 at 0x0400
    rom = _build_synthetic_rom(0x0400, [0x7001, 0x4A38, 0xFA00, 0x66FA])
    c_src, stats = generate_aot_c(rom, max_insns=100)
    assert stats.insns_compiled == 1  # stops right before TST.B ($FA00).W
    assert "blk_000400" in c_src
    assert "blk_000402" not in c_src
    assert RomReader(rom).u16(len(rom)) is None


def test_aot_regions_and_segments_match_interpreter(tmp_path: Path) -> None:
    """Region gotos, once-per-segment checks and overlapping blocks match the
    interpreter for every refresh phase and a range of slice sizes (EXP-0023)."""
    entry = 0x0400
    sub_pc = 0x0500
    sub_mid = 0x0506
    code = [0x207C, 0x00FF, 0x1000, 0x7E14]  # MOVEA.L #$FF1000,A0 ; MOVEQ #20,D7
    loop_pc = entry + len(code) * 2
    code += [
        0x5280, 0xD280, 0xB382, 0xE79A,  # ADDQ.L #1,D0 ; ADD.L D0,D1 ; EOR.L D1,D2 ; ROL.L #3,D2
        0x30C2,  # MOVE.W D2,(A0)+ (may be MMIO: ends a segment)
        0x5643, 0x9883, 0xE96B,  # ADDQ.W #3,D3 ; SUB.L D3,D4 ; LSL.W D4,D3 (variable)
        0x48E7, 0xE000, 0x4CDF, 0x0070,  # MOVEM.L D0-D2,-(A7) ; MOVEM.L (A7)+,D4-D6
        0x4685, 0x3C10,  # NOT.L D5 ; MOVE.W (A0),D6
    ]
    dbra_ext = entry + len(code) * 2 + 2
    code += [0x51CF, (loop_pc - dbra_ext) & 0xFFFF]  # DBRA D7,loop
    for target in (sub_pc, sub_mid):  # BSR.W sub ; BSR.W sub_mid
        ext = entry + len(code) * 2 + 2
        code += [0x6100, (target - ext) & 0xFFFF]
    code += [0x4AFC]  # ILLEGAL
    rom_ba = bytearray(_build_synthetic_rom(entry, code))
    # The block at sub_pc runs through sub_mid, which is also an entry.
    sub_words = [0x7001, 0xD280, 0x3080, 0xD481, 0xD682, 0x7005, 0x4E75]
    rom_ba[sub_pc : sub_pc + len(sub_words) * 2] = _assemble_words(sub_words)
    rom_bytes = bytes(rom_ba)

    c_src, stats = generate_aot_c(rom_bytes, max_insns=2000)
    assert "blk_000500:" in c_src and "blk_000506:" in c_src
    assert "k_off_000500_000506" in c_src and "k_off_000506_000506" in c_src
    assert "AOT_REFRESH_BLOCK" in c_src and "goto blk_" in c_src

    aot_c = tmp_path / "aot.c"
    aot_c.write_text(c_src, encoding="utf-8")
    rom_bin = tmp_path / "rom.bin"
    rom_bin.write_bytes(rom_bytes)
    harness_c = tmp_path / "harness.c"
    harness_c.write_text(
        r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "md_bus.h"

extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);

static uint8_t g_vram[MD_VRAM_SIZE];

static void run(const uint8_t *rom, uint32_t size, bool aot, uint32_t slice,
                uint32_t phase, md_system_t *sys, uint8_t *wram) {
    md_system_init(sys, wram, g_vram, rom, size, false);
    sys->cpu.refresh_at += phase;
    if (aot) {
        m68k_set_aot(&sys->cpu, m68k_aot_run);
    }
    for (int i = 0; i < 100000 && !sys->cpu.faulted; i++) {
        m68k_run(&sys->cpu, slice);
    }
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
    static uint8_t wa[MD_WRAM_SIZE];
    static uint8_t wb[MD_WRAM_SIZE];
    md_system_t *a = calloc(1, sizeof(*a));
    md_system_t *b = calloc(1, sizeof(*b));
    static const uint32_t slices[] = { 1u, 3u, 7u, 17u, 29u, 64u, 90u, 5000u };
    for (uint32_t n = 0; n < 128u * 8u; n++) {
        uint32_t phase = n / 8u;
        uint32_t slice = slices[n % 8u];
        run(rom, (uint32_t)sz, false, slice, phase, a, wa);
        run(rom, (uint32_t)sz, true, slice, phase, b, wb);
        assert(a->cpu.faulted && b->cpu.faulted);
        assert(a->cpu.cycles == b->cpu.cycles);
        assert(a->cpu.instructions == b->cpu.instructions);
        assert(memcmp(a->cpu.d, b->cpu.d, sizeof(a->cpu.d)) == 0);
        assert(memcmp(a->cpu.a, b->cpu.a, sizeof(a->cpu.a)) == 0);
        assert(a->cpu.pc == b->cpu.pc && a->cpu.sr == b->cpu.sr);
        assert(a->cpu.refresh_at == b->cpu.refresh_at);
        assert(memcmp(wa, wb, MD_WRAM_SIZE) == 0);
    }
    free(a);
    free(b);
    free(rom);
    return 0;
}
""",
        encoding="utf-8",
    )
    exe = tmp_path / "harness"
    subprocess.run(
        [
            "clang", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
            f"-I{REPO_ROOT / 'src' / 'mdrt'}",
            str(harness_c), str(aot_c),
            str(REPO_ROOT / "src" / "mdrt" / "m68k.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_vdp.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_bus.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_dac.c"),
            "-o", str(exe),
        ],
        check=True,
    )
    subprocess.run([str(exe), str(rom_bin)], check=True)


def test_aot_dead_flags_within_segment_and_x_live(tmp_path: Path) -> None:
    """Dead-flag elimination drops overwritten CCR updates within a segment,
    preserves X when read after an NZVC-only instruction, and matches the
    interpreter across all 128 refresh phases and slice sizes (EXP-0024)."""
    entry = 0x0400
    code = [
        0x7480,  # MOVEQ #-128, D2 (dead NZVC)
        0x7055,  # MOVEQ #0x55, D0 (dead NZVC)
        0x223C, 0x1234, 0x5678,  # MOVE.L #0x12345678, D1 (dead NZVC)
        0xD240,  # ADD.W D0, D1 (dead ALL -> inlined)
        0xE549,  # LSL.W #2, D1 (dead ALL -> inlined)
        0xE002,  # ASR.B #8, D2 (dead ALL -> inlined)
        0x08C3, 0x0003,  # BSET #3, D3 (dead Z)
        0x5384,  # SUBQ.L #1, D4 (dead ALL -> inlined)
        0x2A04,  # MOVE.L D4, D5 (dead NZVC)
        0xD240,  # ADD.W D0, D1 (X live via ROXL.W -> must keep aot_add_w)
        0x3C01,  # MOVE.W D1, D6 (NZVC overwritten by ROXL.W, X untouched -> dead NZVC)
        0xE356,  # ROXL.W #1, D6 (reads X, writes ALL)
        0xDD42,  # ADDX.W D2, D6 (reads X|Z, writes ALL at segment end)
        0x4AFC,  # ILLEGAL
    ]
    rom_bytes = _build_synthetic_rom(entry, code)
    c_src, _ = generate_aot_c(rom_bytes, max_insns=500)
    assert c_src.count("aot_add_w") == 1
    assert "aot_lsl_w" not in c_src
    assert "aot_asr_b" not in c_src
    assert "aot_sub_l" not in c_src
    assert "aot_nz_l" not in c_src
    assert "aot_nz_w" not in c_src

    aot_c = tmp_path / "aot.c"
    aot_c.write_text(c_src, encoding="utf-8")
    rom_bin = tmp_path / "rom.bin"
    rom_bin.write_bytes(rom_bytes)
    harness_c = tmp_path / "harness.c"
    harness_c.write_text(
        r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "md_bus.h"

extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);
static uint8_t g_vram[MD_VRAM_SIZE];

static void run(const uint8_t *rom, uint32_t size, bool aot, uint32_t slice,
                uint32_t phase, md_system_t *sys, uint8_t *wram) {
    md_system_init(sys, wram, g_vram, rom, size, false);
    sys->cpu.d[3] = 0x10u;
    sys->cpu.d[4] = 0x00010000u;
    sys->cpu.refresh_at += phase;
    if (aot) m68k_set_aot(&sys->cpu, m68k_aot_run);
    for (int i = 0; i < 1000 && !sys->cpu.faulted; i++) {
        m68k_run(&sys->cpu, slice);
    }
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
    static const uint32_t slices[] = { 1u, 3u, 7u, 17u, 29u, 64u, 90u, 5000u };
    for (uint32_t n = 0; n < 128u * 8u; n++) {
        uint32_t phase = n / 8u;
        uint32_t slice = slices[n % 8u];
        run(rom, (uint32_t)sz, false, slice, phase, a, wa);
        run(rom, (uint32_t)sz, true, slice, phase, b, wb);
        assert(a->cpu.faulted && b->cpu.faulted);
        assert(a->cpu.cycles == b->cpu.cycles);
        assert(a->cpu.instructions == b->cpu.instructions);
        assert(memcmp(a->cpu.d, b->cpu.d, sizeof(a->cpu.d)) == 0);
        assert(memcmp(a->cpu.a, b->cpu.a, sizeof(a->cpu.a)) == 0);
        assert(a->cpu.pc == b->cpu.pc && a->cpu.sr == b->cpu.sr);
        assert(a->cpu.refresh_at == b->cpu.refresh_at);
        assert(memcmp(wa, wb, MD_WRAM_SIZE) == 0);
    }
    free(a);
    free(b);
    free(rom);
    return 0;
}
""",
        encoding="utf-8",
    )
    exe = tmp_path / "harness"
    subprocess.run(
        [
            "clang", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
            f"-I{REPO_ROOT / 'src' / 'mdrt'}",
            str(harness_c), str(aot_c),
            str(REPO_ROOT / "src" / "mdrt" / "m68k.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_vdp.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_bus.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_dac.c"),
            "-o", str(exe),
        ],
        check=True,
    )
    subprocess.run([str(exe), str(rom_bin)], check=True)


def test_aot_stream_kernel_splits_block_at_exit_target() -> None:
    """_stream kernel splits its block before NEXT(target) and emits goto blk_."""
    # Four consecutive MOVE.L D1,(A1)+ followed by RTS at 0x0408.
    rom = _build_synthetic_rom(0x0400, [0x22C1, 0x22C1, 0x22C1, 0x22C1, 0x4E75])
    c_src, _ = generate_aot_c(rom, max_insns=100)
    assert "blk_000400:" in c_src
    assert "blk_000408:" in c_src
    assert "goto blk_000408;" in c_src


def test_aot_divu_divs_match_interpreter(tmp_path: Path) -> None:
    """Translated DIVU.W/DIVS.W match the interpreter including overflow and /0."""
    entry = 0x0400
    div0_vec = 0x0500
    code = [
        # D0 = 100, D1 = 7 -> DIVU.W D1, D0
        0x7064, 0x7207, 0x80C1,
        # D2 = 0xFFFF0000, DIVU.W #1, D2 (overflow -> sets V, clears C, keeps N/Z/X)
        0x243C, 0xFFFF, 0x0000, 0x84FC, 0x0001,
        # D3 = -100 (0xFFFFFF9C), D4 = 7 -> DIVS.W D4, D3
        0x769C, 0x7807, 0x87C4,
        # D5 = 0x80000000, DIVS.W #-1, D5 (INT32_MIN / -1 overflow)
        0x2A3C, 0x8000, 0x0000, 0x8BFC, 0xFFFF,
        # D6 = 0 -> DIVU.W D6, D0 (vector 5 divide-by-zero after prior insn)
        0x7C00, 0x80C6,
        0x4AFC,  # ILLEGAL
    ]
    rom_ba = bytearray(_build_synthetic_rom(entry, code))
    struct.pack_into(">I", rom_ba, 5 * 4, div0_vec)
    # div0 handler: ADDQ.L #1, D7 ; RTE
    rom_ba[div0_vec : div0_vec + 4] = _assemble_words([0x5287, 0x4E73])
    rom_bytes = bytes(rom_ba)

    c_src, _ = generate_aot_c(rom_bytes, max_insns=500)
    assert "aot_divu" in c_src and "aot_divs" in c_src

    aot_c = tmp_path / "aot.c"
    aot_c.write_text(c_src, encoding="utf-8")
    rom_bin = tmp_path / "rom.bin"
    rom_bin.write_bytes(rom_bytes)
    harness_c = tmp_path / "harness.c"
    harness_c.write_text(
        r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "md_bus.h"

extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);
static uint8_t g_vram[MD_VRAM_SIZE];

static void run(const uint8_t *rom, uint32_t size, bool aot, uint32_t slice,
                uint32_t phase, md_system_t *sys, uint8_t *wram) {
    md_system_init(sys, wram, g_vram, rom, size, false);
    sys->cpu.refresh_at += phase;
    if (aot) m68k_set_aot(&sys->cpu, m68k_aot_run);
    for (int i = 0; i < 1000 && !sys->cpu.faulted; i++) {
        m68k_run(&sys->cpu, slice);
    }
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
    static const uint32_t slices[] = { 1u, 5u, 17u, 64u, 5000u };
    for (uint32_t n = 0; n < 128u * 5u; n++) {
        uint32_t phase = n / 5u;
        uint32_t slice = slices[n % 5u];
        run(rom, (uint32_t)sz, false, slice, phase, a, wa);
        run(rom, (uint32_t)sz, true, slice, phase, b, wb);
        assert(a->cpu.faulted && b->cpu.faulted);
        assert(a->cpu.d[7] == 1u && b->cpu.d[7] == 1u);
        assert(a->cpu.cycles == b->cpu.cycles);
        assert(a->cpu.instructions == b->cpu.instructions);
        assert(memcmp(a->cpu.d, b->cpu.d, sizeof(a->cpu.d)) == 0);
        assert(memcmp(a->cpu.a, b->cpu.a, sizeof(a->cpu.a)) == 0);
        assert(a->cpu.pc == b->cpu.pc && a->cpu.sr == b->cpu.sr);
        assert(a->cpu.refresh_at == b->cpu.refresh_at);
        assert(memcmp(wa, wb, MD_WRAM_SIZE) == 0);
    }
    free(a);
    free(b);
    free(rom);
    return 0;
}
""",
        encoding="utf-8",
    )
    exe = tmp_path / "harness"
    subprocess.run(
        [
            "clang", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
            f"-I{REPO_ROOT / 'src' / 'mdrt'}",
            str(harness_c), str(aot_c),
            str(REPO_ROOT / "src" / "mdrt" / "m68k.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_vdp.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_bus.c"),
            str(REPO_ROOT / "src" / "mdrt" / "md_dac.c"),
            "-o", str(exe),
        ],
        check=True,
    )
    subprocess.run([str(exe), str(rom_bin)], check=True)


def test_ym_call_sites_need_the_driver_signature() -> None:
    """JSR d16(PC) sites of the YM2612 write routines (EXP-0027)."""
    from tools.m68k.aot_kernels import Kernels, _ym_call

    rom = bytearray(0x74000)
    site = 0x73100
    # JSR $73206(PC): displacement from site + 2.
    rom[site : site + 4] = b"\x4e\xba" + (0x73206 - site - 2).to_bytes(2, "big")
    template = _ym_call(bytes(rom), site)
    assert template is not None
    assert "AOT_YM_R1" in template
    assert f"NEXT({site + 4:#x});" in template
    # Another target or opcode is not a call site.
    assert _ym_call(bytes(rom), site + 4) is None
    rom[site + 2 : site + 4] = (0x73208 - site - 2).to_bytes(2, "big")
    assert _ym_call(bytes(rom), site) is None
    # Without the driver's exact code, no site becomes a kernel entry.
    rom[site + 2 : site + 4] = (0x73206 - site - 2).to_bytes(2, "big")
    kernels = Kernels(bytes(rom))
    assert not kernels.ym
    assert not kernels.is_call_entry(site)
    assert kernels.emit(site, set()) == []
