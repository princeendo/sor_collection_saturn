"""Synthetic unit tests for the static AOT 68000-to-C translator."""

from __future__ import annotations

import struct
import subprocess
from pathlib import Path

import pytest

from tools.m68k import aot_recomp
from tools.m68k.aot_recomp import RomReader, generate_aot_c, main
from tools.m68k.test_points import DEFAULT_LIMIT
from tools.m68k.test_points import test_points as find_test_points

REPO_ROOT = Path(__file__).resolve().parents[2]


def _assemble_words(words: list[int]) -> bytes:
    return b"".join(struct.pack(">H", w & 0xFFFF) for w in words)


def _build_synthetic_rom(entry_pc: int, code_words: list[int]) -> bytes:
    rom = bytearray(b"\x4e\x71" * 0x1000)  # 8 KiB NOP-filled ROM
    struct.pack_into(">II", rom, 0, 0x00FFF000, entry_pc)
    for i, w in enumerate(code_words):
        struct.pack_into(">H", rom, entry_pc + i * 2, w & 0xFFFF)
    return bytes(rom)


def _timing_rom() -> bytes:
    """Code that exercises every refresh-related output: multi-instruction
    segments, MOVEM.L, a variable shift, DIVU, bus accesses (the VDP HV
    counter and Z80 RAM) and the stream kernel (EXP-0035)."""
    entry = 0x0400
    code = [
        0x207C, 0x00FF, 0x1000,  # MOVEA.L #$FF1000,A0
        0x227C, 0x00FF, 0x2000,  # MOVEA.L #$FF2000,A1
        0x247C, 0x00A0, 0x0100,  # MOVEA.L #$A00100,A2
        0x267C, 0x00C0, 0x0008,  # MOVEA.L #$C00008,A3
        0x7E14,  # MOVEQ #20,D7
    ]
    loop_pc = entry + len(code) * 2
    code += [
        0x5280, 0xD280,  # ADDQ.L #1,D0 ; ADD.L D0,D1
        0xB382, 0xE79A,  # EOR.L D1,D2 ; ROL.L #3,D2
        0x30C2,  # MOVE.W D2,(A0)+
        0x5643, 0x9883, 0xE96B,  # ADDQ.W #3,D3 ; SUB.L D3,D4 ; LSL.W D4,D3 (variable)
        0x48E7, 0xE000, 0x4CDF, 0x0070,  # MOVEM.L D0-D2,-(A7) ; MOVEM.L (A7)+,D4-D6
        0x4685,  # NOT.L D5
        0x3C13, 0xD246,  # MOVE.W (A3),D6 (HV counter) ; ADD.W D6,D1
        0x14C1,  # MOVE.B D1,(A2)+ (Z80 RAM)
        0x7A07, 0x82C5,  # MOVEQ #7,D5 ; DIVU.W D5,D1
    ]
    dbra_ext = entry + len(code) * 2 + 2
    code += [0x51CF, (loop_pc - dbra_ext) & 0xFFFF]  # DBRA D7,loop
    code += [0x22C1, 0x22C1, 0x22C1, 0x22C1]  # MOVE.L D1,(A1)+ x4 (stream kernel)
    code += [0x4AFC]  # ILLEGAL
    return _build_synthetic_rom(entry, code)


GOLDEN = Path(__file__).with_name("data") / "aot_exact_golden.c"


def test_exact_output_unchanged_but_for_timing_header() -> None:
    """Exact output stays as it was before bulk output existed (EXP-0035).

    The golden file was written from the generator once the timing header,
    m68k_aot_timing and the dispatcher's mode guard were in place, and before
    any refresh-related generation changed."""
    c_src, _ = generate_aot_c(_timing_rom(), max_insns=2000)
    assert c_src.splitlines()[0] == "#define AOT_TIMING 0"
    assert "const uint8_t m68k_aot_timing = AOT_TIMING;" in c_src
    assert c_src == GOLDEN.read_text(encoding="utf-8")


def test_bulk_output_has_no_refresh_code() -> None:
    """Bulk output drops the refresh deadline, its tables and its stubs."""
    for timing, value in (("bulk", 1), ("transfer", 2)):
        c_src, _ = generate_aot_c(_timing_rom(), max_insns=2000, timing=timing)
        assert c_src.splitlines()[0] == f"#define AOT_TIMING {value}"
        for word in ("rdl", "AOT_REFRESH", "k_off_", "lim", "cold_", "k_fetch_"):
            assert word not in c_src, word
        # Bulk: one comparison per segment, leaving with the segment's first
        # PC. Transfer: none before an instruction.
        segment_check = "if (AOT_UNLIKELY(cyc + 4u >= budget)) { exit_pc = 0x"
        assert (segment_check in c_src) == (timing == "bulk")
        # The stream kernel still runs, timed without a refresh table.
        assert "md_bus_write_stream" in c_src and "goto blk_" in c_src


def test_cli_rejects_unknown_timing(tmp_path: Path) -> None:
    rom = tmp_path / "rom.bin"
    rom.write_bytes(_timing_rom())
    with pytest.raises(SystemExit) as exc:
        main([str(rom), str(tmp_path / "out.c"), "--timing", "fast"])
    assert exc.value.code != 0
    assert main([str(rom), str(tmp_path / "out.c"), "--timing", "bulk"]) == 0
    out = (tmp_path / "out.c").read_text(encoding="utf-8")
    assert out.startswith("#define AOT_TIMING 1\n")


_BULK_HARNESS = r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "md_bus.h"

extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);
extern const uint8_t m68k_aot_timing;
static uint8_t g_vram[MD_VRAM_SIZE];

static uint64_t g_aot_insns;
static uint64_t g_lost;
/* Static test points (transfer timing), and runs that ended at one. */
static const uint32_t g_points[] = { POINTS };
static const uint32_t g_npoints = NPOINTS;
static uint64_t g_point_ends;
HITS_DECL

/* m68k_aot_run, counting the instructions translated code runs. */
static uint32_t counted_aot_run(m68k_t *cpu, uint32_t budget) {
    uint64_t before = cpu->instructions;
    uint32_t ran = m68k_aot_run(cpu, budget);
    g_aot_insns += cpu->instructions - before;
    return ran;
}

static void init(const uint8_t *rom, uint32_t size, bool aot, uint32_t carry,
                 md_system_t *sys, uint8_t *wram) {
    md_system_init(sys, wram, g_vram, rom, size, false);
    md_system_set_timing(sys, TIMING_MODE);
    m68k_set_test_points(&sys->cpu, g_points, g_npoints);
    sys->cpu.bulk_carry = carry;
    if (aot) m68k_set_aot(&sys->cpu, counted_aot_run);
}

static void step(md_system_t *sys, uint32_t slice) {
    if (slice == 0u) {
        md_system_step_frame(sys); /* line by line: the HV counter moves */
    } else {
        m68k_run(&sys->cpu, slice);
    }
}

static void check_same(const md_system_t *a, const md_system_t *b) {
    assert(a->cpu.cycles == b->cpu.cycles);
    assert(a->cpu.instructions == b->cpu.instructions);
    assert(a->cpu.pc == b->cpu.pc);
    assert(a->cpu.delay_cycles_total == b->cpu.delay_cycles_total);
    assert(a->cpu.bulk_carry == b->cpu.bulk_carry);
    assert(a->cpu.irq_deferred_lost_total == b->cpu.irq_deferred_lost_total);
}

int main(int argc, char **argv) {
    (void)argc;
    assert(m68k_aot_timing == TIMING_MODE);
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
    /* Run lengths; 0 is a whole frame. */
    static const uint32_t slices[] = { SLICES };
    const uint32_t nslices = sizeof(slices) / sizeof(slices[0]);
    for (uint32_t n = 0; n < 128u * nslices; n++) {
        uint32_t carry = n / nslices;
        uint32_t slice = slices[n % nslices];
        init(rom, (uint32_t)sz, false, carry, a, wa);
        init(rom, (uint32_t)sz, true, carry, b, wb);
        /* Every run ends on the same instruction boundary. */
        for (int i = 0; i < 100000 && !a->cpu.faulted; i++) {
            /* With FRAMES_BETWEEN, whole frames alternate with the slices. */
            const uint32_t run = (FRAMES_BETWEEN && (i & 1) == 0) ? 0u : slice;
            step(a, run);
            step(b, run);
            check_same(a, b);
            for (uint32_t p = 0u; p < g_npoints; p++) {
                if (b->cpu.pc == g_points[p]) g_point_ends++;
            }
        }
        assert(a->cpu.faulted && b->cpu.faulted);
        assert(a->cpu.fault_pc == FAULT_PC && b->cpu.fault_pc == FAULT_PC);
        assert(memcmp(a->cpu.d, b->cpu.d, sizeof(a->cpu.d)) == 0);
        assert(memcmp(a->cpu.a, b->cpu.a, sizeof(a->cpu.a)) == 0);
        assert(a->cpu.sr == b->cpu.sr);
        assert(memcmp(wa, wb, MD_WRAM_SIZE) == 0);
        assert(memcmp(a->zram, b->zram, sizeof(a->zram)) == 0);
        g_lost += b->cpu.irq_deferred_lost_total;
    }
    assert(g_lost >= LOST_MIN);
    assert(g_point_ends >= POINT_ENDS_MIN);
    assert(g_aot_insns > 0u);
HITS_CHECK
    /* Code generated for a relaxed timing refuses to run an exact-timing CPU. */
    md_system_init(a, wa, g_vram, rom, (uint32_t)sz, false);
    uint64_t cycles = a->cpu.cycles;
    assert(m68k_aot_run(&a->cpu, 1000u) == 0u);
    assert(a->cpu.faulted && a->cpu.cycles == cycles && a->cpu.instructions == 0u);
    free(a);
    free(b);
    free(rom);
    return 0;
}
"""


def _run_bulk_harness(
    tmp_path: Path,
    rom_bytes: bytes,
    c_src: str,
    slices: list[int],
    hits: tuple[str, ...] = (),
    timing: str = "bulk",
    lost_min: int = 0,
    frames_between: bool = False,
    seeds: list[int] | None = None,
    point_ends_min: int = 0,
) -> None:
    """Run translated code for a relaxed timing beside the interpreter, in
    lockstep, for every bulk carry and each run length (0: a whole frame).
    Every run must end on the same instruction boundary; the ROM must end at
    its first ILLEGAL. Each name in hits is a counter the caller put into
    c_src, which must have counted at least once. In transfer timing both
    CPUs get the static test points generate_aot_c used (the same seeds and
    the default limit); at least point_ends_min runs must end at one."""
    points = (
        find_test_points(rom_bytes, seeds or [], DEFAULT_LIMIT)
        if timing == "transfer"
        else []
    )
    fault_pc = rom_bytes.index(b"\x4a\xfc", 0x400)
    aot_c = tmp_path / "aot.c"
    aot_c.write_text(c_src, encoding="utf-8")
    rom_bin = tmp_path / "rom.bin"
    rom_bin.write_bytes(rom_bytes)
    harness_c = tmp_path / "harness.c"
    text = (
        _BULK_HARNESS.replace("TIMING_MODE", f"M68K_TIMING_{timing.upper()}")
        .replace("FAULT_PC", f"0x{fault_pc:04X}u")
        .replace("LOST_MIN", f"{lost_min}u")
        .replace("POINT_ENDS_MIN", f"{point_ends_min}u")
        .replace("NPOINTS", f"{len(points)}u")
        .replace("POINTS", ", ".join(f"0x{p:06X}u" for p in points) or "0u")
        .replace("FRAMES_BETWEEN", str(int(frames_between)))
        .replace("SLICES", ", ".join(f"{n}u" for n in slices))
        .replace("HITS_DECL", "".join(f"extern unsigned long {h};\n" for h in hits))
        .replace("HITS_CHECK", "".join(f"    assert({h} > 0u);\n" for h in hits))
    )
    harness_c.write_text(text, encoding="utf-8")
    exe = tmp_path / "harness"
    subprocess.run(
        [
            "clang", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
            "-DMDRT_IRQ_LOST", f"-I{REPO_ROOT / 'src' / 'mdrt'}",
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


def _count_hits(c_src: str, marks: dict[str, str]) -> str:
    """c_src with a counter incremented after each line equal to a mark."""
    decls = "".join(f"unsigned long {name};\n" for name in marks)
    for name, line in marks.items():
        assert line in c_src, line
        indent = line[: len(line) - len(line.lstrip())]
        c_src = c_src.replace(line, f"{line}{indent}    {name}++;\n")
    head = '#include "m68k_aot.h"\n'
    return c_src.replace(head, head + decls, 1)


@pytest.mark.parametrize("timing", ["bulk", "transfer"])
@pytest.mark.parametrize("block_regions", [False, True])
def test_bulk_output_matches_interpreter(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch, block_regions: bool, timing: str
) -> None:
    """In bulk and transfer timing, translated code and the interpreter end
    every run on the same instruction with the same state, for every bulk
    carry and a range of slice sizes (short ones end runs inside blocks),
    and in whole frames, where the HV counter read depends on the settled
    time (EXP-0035). With one block per region, the dispatcher passes the
    rest of a budget from region to region."""
    if block_regions:
        build = aot_recomp.build_regions
        monkeypatch.setattr(
            aot_recomp, "build_regions",
            lambda blocks, kernels=None: build(blocks, max_insns=1, kernels=kernels),
        )
    rom_bytes = _timing_rom()
    c_src, _ = generate_aot_c(rom_bytes, max_insns=2000, timing=timing)
    assert ("rgn_1(" in c_src) == block_regions
    slices = [*range(1, 65), 90, 200, 5000, 0]
    _run_bulk_harness(tmp_path, rom_bytes, c_src, slices, timing=timing)


@pytest.mark.parametrize("timing", ["bulk", "transfer"])
def test_cold_split_output_matches_interpreter(tmp_path: Path, timing: str) -> None:
    """With the code split into hot and cold regions (EXP-0066), translated
    code still ends every run as the interpreter does: on the host AOT_COLD
    expands to nothing, so only the region boundaries differ."""
    rom_bytes = _timing_rom()
    c_src, stats = generate_aot_c(rom_bytes, max_insns=2000, timing=timing, hot_insns=5)
    assert 0 < stats.cold_insns < stats.insns_compiled
    assert "AOT_COLD static uint32_t rgn_" in c_src
    assert "\nstatic uint32_t rgn_0(" in c_src
    slices = [*range(1, 65), 90, 200, 5000, 0]
    _run_bulk_harness(tmp_path, rom_bytes, c_src, slices, timing=timing)


def test_cold_split_regions_are_wholly_hot_or_cold() -> None:
    """hot_insns (EXP-0066) marks only regions of blocks after the first
    hot_insns instructions, never mixes hot and cold blocks in a region,
    puts one tag of the source at both ends of the cold sections, and leaves
    the output as it was when not given."""
    rom = _timing_rom()
    plain, _ = generate_aot_c(rom, max_insns=2000)
    assert "AOT_COLD" not in plain
    for hot_insns in (1, 5, 13, 100000):
        c_src, stats = generate_aot_c(rom, max_insns=2000, hot_insns=hot_insns)
        lines = c_src.splitlines()
        tags = [ln for ln in lines if ln.startswith("const uint32_t aot_cold_")]
        assert len(tags) == 3 and len({t.split("0x")[-1][:8] for t in tags}) == 1
        assert (
            '#define AOT_COLD __attribute__((section(".aot_cold"), noinline, noclone))'
            in lines
        )
        cold = {int(ln.split("rgn_")[1].split("(")[0])
                for ln in lines if ln.startswith("AOT_COLD static uint32_t rgn_")}
        hot = {int(ln.split("rgn_")[1].split("(")[0])
               for ln in lines if ln.startswith("static uint32_t rgn_")}
        assert hot and not cold & hot
        assert (stats.cold_insns == 0) == (not cold)
        if hot_insns >= stats.insns_compiled:
            assert not cold
    # Regions grouped by kind cover every block once.
    r = RomReader(rom)
    aot_recomp._ROM_SIZE[0] = r.size
    kernels = aot_recomp.Kernels(rom)
    seeds = aot_recomp.translator_seeds(r, kernels, [], [])
    blocks = aot_recomp.build_blocks(r, seeds=seeds, max_insns=2000, kernels=kernels)
    assert len(blocks) > 2
    flags = [i < 2 for i in range(len(blocks))]
    regions = aot_recomp.build_regions(blocks, kernels=kernels, hot=flags)
    assert sorted(bi for m in regions for bi in m) == list(range(len(blocks)))
    for members in regions:
        assert len({flags[bi] for bi in members}) == 1


def test_cli_hot_insns_reports_cold_instructions(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    """--hot-insns passes the split through and reports the cold share."""
    rom_path = tmp_path / "rom.bin"
    rom_path.write_bytes(_timing_rom())
    out = tmp_path / "aot.c"
    assert main([str(rom_path), str(out), "--max-insns", "2000", "--hot-insns", "5"]) == 0
    assert "cold_insns=" in capsys.readouterr().out
    assert "AOT_COLD static uint32_t rgn_" in out.read_text(encoding="utf-8")


@pytest.mark.parametrize("timing", ["bulk", "transfer"])
def test_bulk_poll_kernels_match_interpreter(tmp_path: Path, timing: str) -> None:
    """The YM2612 poll loop and the DMA wait kernel (0x7FE4) end their polls
    on the same iteration, time and state as the interpreter in bulk and
    transfer timing, in whole frames for every bulk carry (EXP-0035). The
    program writes the YM2612 and polls its busy flag six times, then starts
    a short and a long VRAM fill and waits for each in the 0x7FE4 loop."""
    rom = bytearray(b"\x4e\x71" * 0x8000)  # 64 KiB NOP-filled ROM
    struct.pack_into(">II", rom, 0, 0x00FFF000, 0x0400)
    code = [
        0x45F9, 0x00A0, 0x4000,  # LEA $A04000,A2
        0x7605,  # MOVEQ #5,D3
        0x14BC, 0x002A,  # 0x408: MOVE.B #$2A,(A2) (YM2612 address)
        0x1543, 0x0001,  # MOVE.B D3,1(A2) (YM2612 data: busy)
        0x0812, 0x0007, 0x66FA,  # 0x410: BTST.B #7,(A2) ; BNE.S 0x410
        0x51CB, 0xFFF0,  # DBRA D3,0x408
        0x2C7C, 0x00C0, 0x0004,  # MOVEA.L #$C00004,A6
        0x3CBC, 0x8114,  # MOVE.W #$8114,(A6): display off, DMA on
        0x3CBC, 0x8F02,  # MOVE.W #$8F02,(A6): increment 2
    ]
    for length in (0x0020, 0x2000):
        code += [
            0x3CBC, 0x9780,  # MOVE.W #$9780,(A6): DMA fill
            0x3CBC, 0x9300 | (length & 0xFF),  # length, low
            0x3CBC, 0x9400 | (length >> 8),  # length, high
            0x2CBC, 0x4000, 0x0080,  # MOVE.L #$40000080,(A6): VRAM 0, DMA
            0x3D7C, 0x1234, 0xFFFC,  # MOVE.W #$1234,-4(A6): fill starts
            0x4EB9, 0x0000, 0x7FE4,  # JSR $7FE4
        ]
    code += [0x4AFC]  # ILLEGAL
    rom[0x400 : 0x400 + 2 * len(code)] = _assemble_words(code)
    # The DMA wait loop: MOVE.W (A6),D7 ; ANDI.W #2,D7 ; BNE.S ; RTS
    rom[0x7FE4:0x7FEE] = _assemble_words([0x3E16, 0x0247, 0x0002, 0x66F8, 0x4E75])
    rom_bytes = bytes(rom)
    c_src, _ = generate_aot_c(rom_bytes, max_insns=500, timing=timing)
    marks = {
        "g_hits_ym_poll": "        if (spun != 0u) {\n",
        "g_hits_dma_wait": "        if (polls != 0u) {\n",
    }
    c_src = _count_hits(c_src, marks)
    _run_bulk_harness(tmp_path, rom_bytes, c_src, [0], tuple(marks), timing)


@pytest.mark.parametrize("timing", ["bulk", "transfer"])
def test_relaxed_short_loop_matches_interpreter(tmp_path: Path, timing: str) -> None:
    """A loop of four work RAM stores and a DBRA (42 cycles) ends every run
    of 1 to 200 cycles where the interpreter does, for every bulk carry: in
    transfer timing, at the first DBRA at or after the target (EXP-0035)."""
    rom = _build_synthetic_rom(0x400, [
        0x207C, 0x00FF, 0x0000,  # MOVEA.L #$FF0000,A0
        0x3E3C, 0x00FF,  # MOVE.W #$00FF,D7
        0x3080, 0x3080, 0x3080, 0x3080,  # 0x40A: MOVE.W D0,(A0) x4
        0x51CF, 0xFFF6,  # DBRA D7,0x40A
        0x4AFC,  # ILLEGAL
    ])
    c_src, _ = generate_aot_c(rom, max_insns=100, timing=timing)
    _run_bulk_harness(tmp_path, rom, c_src, list(range(1, 201)), timing=timing)


@pytest.mark.parametrize("timing", ["bulk", "transfer"])
def test_relaxed_interrupt_requests_match_interpreter(
    tmp_path: Path, timing: str
) -> None:
    """VDP writes from translated code that raise and drop the V-Int level
    (a delayed interrupt request and a slice break, EXP-0035) end every
    frame with the interpreter's state. Bulk timing takes V-Int after the
    NOP that follows the request. In transfer timing the request waits for
    the DBRA, which ends the loop's only block; V-Int is off again by then,
    so no interrupt is taken and the request counts as lost."""
    rom = bytearray(_build_synthetic_rom(0x400, [
        0x2C7C, 0x00C0, 0x0004,  # MOVEA.L #$C00004,A6
        0x3E3C, 0x7FFF,  # MOVE.W #$7FFF,D7
        0x46FC, 0x2000,  # MOVE #$2000,SR
        0x3CBC, 0x8164,  # 0x40E: MOVE.W #$8164,(A6): V-Int on
        0x4E71, 0x4E71, 0x4E71,  # NOP x3
        0x3CBC, 0x8104,  # MOVE.W #$8104,(A6): V-Int off
        0x4E71,  # NOP
        0x51CF, 0xFFEE,  # DBRA D7,0x40E
        0x4AFC,  # ILLEGAL
    ]))
    struct.pack_into(">I", rom, 30 * 4, 0x600)  # level 6 autovector
    rom[0x600:0x604] = _assemble_words([0x5246, 0x4E73])  # ADDQ.W #1,D6 ; RTE
    c_src, _ = generate_aot_c(bytes(rom), max_insns=100, timing=timing)
    if timing == "bulk":
        c_src = _count_hits(c_src, {"g_hits_vint": "blk_000600:\n"})
        _run_bulk_harness(tmp_path, bytes(rom), c_src, [0], ("g_hits_vint",), timing)
    else:
        _run_bulk_harness(tmp_path, bytes(rom), c_src, [0], (), timing, lost_min=1)


@pytest.mark.parametrize("timing", ["bulk", "transfer"])
def test_relaxed_lost_interrupt_requests_match_interpreter(
    tmp_path: Path, timing: str
) -> None:
    """Translated code and the interpreter count the same interrupt requests
    lost to waiting for a test point (EXP-0035). The requests come from
    translated blocks (seeded at 0x412 and 0x426); the SR writes are left to
    the interpreter. Enabling V-Int right before MOVE #$2700,SR loses
    nothing (the SR write is the instruction after the request); with a NOP
    between, transfer timing loses the request."""
    rom = bytearray(_build_synthetic_rom(0x400, [
        0x2C7C, 0x00C0, 0x0004,  # MOVEA.L #$C00004,A6
        0x3E3C, 0x0FFF,  # MOVE.W #$0FFF,D7
        0x46FC, 0x2000,  # 0x40A: MOVE #$2000,SR
        0x6002, 0x4E71,  # BRA.S 0x412 ; NOP
        0x3CBC, 0x8164,  # 0x412: MOVE.W #$8164,(A6): V-Int on
        0x46FC, 0x2700,  # MOVE #$2700,SR
        0x3CBC, 0x8104,  # MOVE.W #$8104,(A6): V-Int off
        0x46FC, 0x2000,  # MOVE #$2000,SR
        0x6002, 0x4E71,  # BRA.S 0x426 ; NOP
        0x3CBC, 0x8164,  # 0x426: MOVE.W #$8164,(A6): V-Int on
        0x4E71,  # NOP
        0x46FC, 0x2700,  # MOVE #$2700,SR
        0x3CBC, 0x8104,  # MOVE.W #$8104,(A6): V-Int off
        0x51CF, 0xFFD4,  # DBRA D7,0x40A
        0x4AFC,  # ILLEGAL
    ]))
    struct.pack_into(">I", rom, 30 * 4, 0x600)  # level 6 autovector
    rom[0x600:0x604] = _assemble_words([0x5246, 0x4E73])  # ADDQ.W #1,D6 ; RTE
    c_src, _ = generate_aot_c(
        bytes(rom), seeds=[0x412, 0x426], max_insns=100, timing=timing
    )
    assert ("AOT_INSN_INDEX" in c_src) == (timing == "transfer")
    _run_bulk_harness(
        tmp_path, bytes(rom), c_src, [0], timing=timing,
        lost_min=1 if timing == "transfer" else 0, seeds=[0x412, 0x426],
    )


@pytest.mark.parametrize("timing", ["bulk", "transfer"])
def test_relaxed_translated_request_served_in_translated_code(
    tmp_path: Path, timing: str
) -> None:
    """A delayed V-Int request raised by translated code and served at a
    translated test point (the BRA, in transfer timing) is acknowledged at
    the same settled time as in the interpreter, which settles, then serves
    (EXP-0035). Whole frames (which raise V-Int) alternate with short
    slices, for every bulk carry; the handler runs in translated code."""
    rom = bytearray(_build_synthetic_rom(0x400, [
        0x2C7C, 0x00C0, 0x0004,  # MOVEA.L #$C00004,A6
        0x3E3C, 0x7FFF,  # MOVE.W #$7FFF,D7 (about 12 frames)
        0x46FC, 0x2000,  # MOVE #$2000,SR
        0x3CBC, 0x8164,  # 0x40E: MOVE.W #$8164,(A6): V-Int on
        0x4E71,  # NOP
        0x6000, 0x0002,  # BRA.W 0x418 (a test point)
        0x3CBC, 0x8104,  # 0x418: MOVE.W #$8104,(A6): V-Int off
        0x51CF, 0xFFF0,  # DBRA D7,0x40E
        0x4AFC,  # ILLEGAL
    ]))
    struct.pack_into(">I", rom, 30 * 4, 0x600)  # level 6 autovector
    rom[0x600:0x604] = _assemble_words([0x5246, 0x4E73])  # ADDQ.W #1,D6 ; RTE
    c_src, _ = generate_aot_c(bytes(rom), seeds=[0x40E], max_insns=100, timing=timing)
    block = c_src[c_src.index("blk_00040e:") :]
    assert "goto blk_000418" in block.split("blk_000418:")[0]  # BRA translated
    c_src = _count_hits(c_src, {"g_hits_vint": "blk_000600:\n"})
    _run_bulk_harness(
        tmp_path, bytes(rom), c_src, [1, 3, 8, 21, 55],
        ("g_hits_vint",), timing, frames_between=True, seeds=[0x40E],
    )


def test_transfer_static_test_points_match_interpreter(tmp_path: Path) -> None:
    """A loop whose straight-line body (about 340 cycles) gets static test
    points: translated code tests the budget before each listed instruction,
    and runs end there exactly where the interpreter's do, in short slices
    alternating with whole frames, for every bulk carry (EXP-0035). The body
    enables V-Int with the mask at 0 and disables it 120 cycles later: the
    request waits for the static test point between, and the handler runs."""
    loop = 0x412
    body = (
        [0x30C0] * 12  # MOVE.W D0,(A0)+ x12
        + [0x3CBC, 0x8164]  # MOVE.W #$8164,(A6): V-Int on
        + [0x5240] * 30  # ADDQ.W #1,D0 x30
        + [0x3CBC, 0x8104]  # MOVE.W #$8104,(A6): V-Int off
        + [0x3100] * 12  # MOVE.W D0,-(A0) x12
    )
    dbra_ext = loop + 2 * len(body) + 2
    rom = bytearray(_build_synthetic_rom(0x400, [
        0x207C, 0x00FF, 0x0000,  # MOVEA.L #$FF0000,A0
        0x2C7C, 0x00C0, 0x0004,  # MOVEA.L #$C00004,A6
        0x3E3C, 0x03FF,  # MOVE.W #$03FF,D7
        0x46FC, 0x2000,  # MOVE #$2000,SR
        *body,  # 0x412
        0x51CF, (loop - dbra_ext) & 0xFFFF,  # DBRA D7,loop
        0x4AFC,  # ILLEGAL
    ]))
    struct.pack_into(">I", rom, 30 * 4, 0x600)  # level 6 autovector
    rom[0x600:0x604] = _assemble_words([0x5246, 0x4E73])  # ADDQ.W #1,D6 ; RTE
    rom_bytes = bytes(rom)
    points = find_test_points(rom_bytes, [loop], DEFAULT_LIMIT)
    assert len(points) >= 2 and all(loop < p < dbra_ext for p in points)
    # The SR write is left to the interpreter; the loop is seeded.
    c_src, _ = generate_aot_c(rom_bytes, seeds=[loop], max_insns=200, timing="transfer")
    for p in points:
        assert f"{{ exit_pc = 0x{p:08X}u; goto out; }}" in c_src
    c_src = _count_hits(c_src, {"g_hits_vint": "blk_000600:\n"})
    _run_bulk_harness(
        tmp_path, rom_bytes, c_src, list(range(1, 201)), ("g_hits_vint",),
        timing="transfer", frames_between=True, seeds=[loop], point_ends_min=1,
    )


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


def test_bulk_settles_once_per_instruction(tmp_path: Path) -> None:
    """A second bus access in one instruction sees the time after the first
    one's wait state with no bulk delay added, as in the interpreter, which
    settles only between instructions (EXP-0035). Every access waits one
    cycle and records the time it sees."""
    entry = 0x0400
    code = [
        0x247C, 0x0020, 0x0000,  # MOVEA.L #$200000,A2
        0x287C, 0x0030, 0x0000,  # MOVEA.L #$300000,A4
        0xB90A, 0x4E71, 0x60FA,  # loop: CMPM.B (A2)+,(A4)+ ; NOP ; BRA.S loop
    ]
    rom_bytes = _build_synthetic_rom(entry, code)
    c_src, _ = generate_aot_c(rom_bytes, max_insns=100, timing="bulk")
    assert "blk_00040c:" in c_src
    aot_c = tmp_path / "aot.c"
    aot_c.write_text(c_src, encoding="utf-8")
    harness_c = tmp_path / "harness.c"
    harness_c.write_text(
        r"""
#include <assert.h>
#include <string.h>
#include "m68k.h"

extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);

#define ROM_SIZE 0x2000u
static const uint8_t g_rom[ROM_SIZE] = { ROM_BYTES };
static _Alignas(4) uint8_t g_wram[0x10000];
static m68k_t *g_cpu;
static uint64_t g_seen[1024];
static unsigned g_count;
static uint64_t g_aot_insns;

static uint32_t counted_aot_run(m68k_t *cpu, uint32_t budget) {
    uint64_t before = cpu->instructions;
    uint32_t ran = m68k_aot_run(cpu, budget);
    g_aot_insns += cpu->instructions - before;
    return ran;
}

static uint8_t rd8(void *ctx, uint32_t a) {
    (void)ctx;
    a &= 0xFFFFFFu;
    if (a < ROM_SIZE) return g_rom[a];
    if (a >= 0xE00000u) return g_wram[a & 0xFFFFu];
    m68k_add_wait(g_cpu, 1u);
    if (g_count < 1024u) g_seen[g_count++] = m68k_now(g_cpu);
    return (uint8_t)a;
}
static uint16_t rd16(void *ctx, uint32_t a) {
    return (uint16_t)((rd8(ctx, a) << 8) | rd8(ctx, a + 1u));
}
static uint32_t rd32(void *ctx, uint32_t a) {
    return ((uint32_t)rd16(ctx, a) << 16) | rd16(ctx, a + 2u);
}
static void wr8(void *ctx, uint32_t a, uint8_t v) {
    (void)ctx;
    if ((a & 0xFFFFFFu) >= 0xE00000u) g_wram[a & 0xFFFFu] = v;
}
static void wr16(void *ctx, uint32_t a, uint16_t v) {
    wr8(ctx, a, (uint8_t)(v >> 8));
    wr8(ctx, a + 1u, (uint8_t)v);
}
static void wr32(void *ctx, uint32_t a, uint32_t v) {
    wr16(ctx, a, (uint16_t)(v >> 16));
    wr16(ctx, a + 2u, (uint16_t)v);
}

static void run(m68k_t *cpu, bool aot, uint32_t carry, uint64_t *seen) {
    m68k_bus_t bus = {
        .read8 = rd8, .read16 = rd16, .read32 = rd32,
        .write8 = wr8, .write16 = wr16, .write32 = wr32,
        .fast_rom = g_rom, .fast_rom_size = ROM_SIZE, .fast_wram = g_wram,
    };
    g_cpu = cpu;
    g_count = 0u;
    m68k_init(cpu, &bus);
    m68k_reset(cpu);
    m68k_set_timing(cpu, M68K_TIMING_BULK);
    cpu->bulk_carry = carry;
    if (aot) m68k_set_aot(cpu, counted_aot_run);
    while (g_count < 1024u && !cpu->faulted) {
        (void)m68k_run(cpu, 1000u);
    }
    memcpy(seen, g_seen, sizeof(g_seen));
}

int main(void) {
    static m68k_t a, b;
    static uint64_t sa[1024], sb[1024];
    for (uint32_t carry = 0u; carry < M68K_BULK_PERIOD; carry++) {
        run(&a, false, carry, sa);
        g_aot_insns = 0u;
        run(&b, true, carry, sb);
        assert(g_aot_insns > b.instructions / 2u);
        assert(memcmp(sa, sb, sizeof(sa)) == 0);
    }
    return 0;
}
""".replace("ROM_BYTES", ", ".join(str(x) for x in rom_bytes)),
        encoding="utf-8",
    )
    exe = tmp_path / "harness"
    subprocess.run(
        [
            "clang", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
            f"-I{REPO_ROOT / 'src' / 'mdrt'}",
            str(harness_c), str(aot_c), str(REPO_ROOT / "src" / "mdrt" / "m68k.c"),
            "-o", str(exe),
        ],
        check=True,
    )
    subprocess.run([str(exe)], check=True)


def test_aot_idle_poll_and_rom_reader_bounds(tmp_path: Path) -> None:
    """AOT stops before WRAM idle-spin loops so idle skip handles them."""
    # TST.B ($FA00).W ; BNE.S -6 at 0x0402 after MOVEQ #1, D0 at 0x0400
    rom = _build_synthetic_rom(0x0400, [0x7001, 0x4A38, 0xFA00, 0x66FA])
    c_src, stats = generate_aot_c(rom, max_insns=100)
    assert stats.insns_compiled == 1  # stops right before TST.B ($FA00).W
    assert "blk_000400" in c_src
    assert "blk_000402" not in c_src
    assert RomReader(rom).u16(len(rom)) is None


@pytest.mark.parametrize("hot_insns", [None, 6])
def test_aot_regions_and_segments_match_interpreter(
    tmp_path: Path, hot_insns: int | None
) -> None:
    """Region gotos, once-per-segment checks and overlapping blocks match the
    interpreter for every refresh phase and a range of slice sizes (EXP-0023),
    also with the code split into hot and cold regions (EXP-0066)."""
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

    c_src, stats = generate_aot_c(rom_bytes, max_insns=2000, hot_insns=hot_insns)
    assert "blk_000500:" in c_src and "blk_000506:" in c_src
    assert "k_off_000500_000506" in c_src and "k_off_000506_000506" in c_src
    assert "AOT_REFRESH_BLOCK" in c_src and "goto blk_" in c_src
    assert ("AOT_COLD static uint32_t rgn_" in c_src) == (hot_insns is not None)
    assert ("[] AOT_COLD_DATA = {" in c_src) == (hot_insns is not None)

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


def test_ym_driver_bulk_form_has_one_time_read(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    """The YM2612 driver's relaxed form reads the time only in aot_ym_access,
    which settles first; a second read of cpu->cycles fails generation."""
    from tools.m68k import aot_kernels

    assert any("aot_bulk_settle" in ln for ln in aot_kernels._ym_driver_bulk())
    driver = (aot_kernels._ROOT / "ym_driver.h.inc").read_text()
    anchor = "static void aot_ym_rts(aot_ym_t *k) {\n"
    assert anchor in driver
    (tmp_path / "ym_driver.h.inc").write_text(
        driver.replace(anchor, anchor + "    (void)k->cpu->cycles;\n")
    )
    monkeypatch.setattr(aot_kernels, "_ROOT", tmp_path)
    with pytest.raises(ValueError, match="reads the time"):
        aot_kernels._ym_driver_bulk()


def test_transfer_output_tests_only_at_transfers() -> None:
    """Transfer timing tests the budget once per block, after its last
    instruction when that is a control transfer (EXP-0035): a loop of four
    MOVE.W D0,(A0) and a BNE gets one test, after the BNE."""
    entry = 0x0400
    rom = _build_synthetic_rom(entry, [0x3080] * 4 + [0x66F6, 0x4AFC])
    c_src, _ = generate_aot_c(rom, max_insns=100, timing="transfer")
    lines = c_src.splitlines()
    start = lines.index(f"blk_{entry:06x}:")
    end = next(i for i in range(start + 1, len(lines)) if lines[i] == "dispatch:")
    block = lines[start:end]
    tests = [i for i, ln in enumerate(block) if ">= budget" in ln]
    assert len(tests) == 1
    # After both outcomes of the BNE, before the jump to its successor.
    taken = max(i for i, ln in enumerate(block) if "exit_pc = 0x0000040Au;" in ln)
    jump = block.index(f"    if (exit_pc == 0x{entry:08X}u) goto blk_{entry:06x};")
    assert taken < tests[0] < jump
    assert sum(ln.count("aot_w16(") for ln in block) == 4


def test_test_point_predicate_matches_runtime(tmp_path: Path) -> None:
    """The decoder's test points are the runtime's (m68k_is_test_point) for
    every opcode, and decoded instructions carry them (EXP-0035)."""
    prog = tmp_path / "tp.c"
    prog.write_text(
        '#include <stdio.h>\n#include "m68k.h"\n'
        "int main(void) {\n"
        "    for (unsigned op = 0; op < 0x10000u; op++) {\n"
        "        putchar(m68k_is_test_point((uint16_t)op) ? '1' : '0');\n"
        "    }\n"
        "    return 0;\n"
        "}\n",
        encoding="utf-8",
    )
    exe = tmp_path / "tp"
    subprocess.run(
        [
            "clang", "-std=c11", "-Wall", "-Wextra", "-Werror",
            f"-I{REPO_ROOT / 'src' / 'mdrt'}", str(prog),
            str(REPO_ROOT / "src" / "mdrt" / "m68k.c"), "-o", str(exe),
        ],
        check=True,
    )
    run = subprocess.run([str(exe)], check=True, capture_output=True, text=True)
    table = run.stdout
    assert table == "".join(
        "1" if aot_recomp.is_test_point(op) else "0" for op in range(0x10000)
    )
    rom = RomReader(_build_synthetic_rom(0x400, [0x3080, 0x66FC, 0x4E75]))
    decoded = [aot_recomp.decode_insn(rom, pc) for pc in (0x400, 0x402, 0x404)]
    assert [d.test_point for d in decoded if d is not None] == [False, True, True]


def test_sr_writes_translate_only_for_transfer_and_end_their_block() -> None:
    """EXP-0071: ORI #,SR, MOVE (A7)+,SR and RTE stay with the interpreter in
    decode_insn; build_blocks(sr_writes=True) translates them as block ends
    that clear the budget, guard supervisor mode and continue at the next
    instruction (RTE: its popped PC)."""
    code = [
        0x40E7,          # $400 MOVE SR,-(A7)
        0x007C, 0x0700,  # $402 ORI #$0700,SR
        0x7001,          # $406 MOVEQ #1,D0
        0x46DF,          # $408 MOVE (A7)+,SR
        0x4E73,          # $40A RTE
    ]
    rom = RomReader(_build_synthetic_rom(0x400, code))
    assert aot_recomp.decode_insn(rom, 0x402) is None
    assert aot_recomp.decode_insn(rom, 0x408) is None
    assert aot_recomp.decode_insn(rom, 0x40A) is None
    plain = aot_recomp.build_blocks(rom, seeds=[0x400], max_insns=50)
    assert [len(b.insns) for b in plain] == [1]
    blocks = aot_recomp.build_blocks(rom, seeds=[0x400], max_insns=50, sr_writes=True)
    assert [(b.entry_pc, len(b.insns)) for b in blocks] == [(0x400, 2), (0x406, 2), (0x40A, 1)]
    ori, move, rte = blocks[0].insns[1], blocks[1].insns[1], blocks[2].insns[0]
    for insn in (ori, move, rte):
        assert insn.test_point and not insn.fallthrough
        assert "budget = 0u;" in insn.lines
        assert insn.lines[0].startswith("if (AOT_UNLIKELY((cpu->sr & AOT_SR_S) == 0u))")
    assert (ori.fixed_cycles, move.fixed_cycles, rte.fixed_cycles) == (20, 16, 20)
    assert ori.static_targets == [0x406] and move.static_targets == [0x40A]
    assert rte.static_targets == [] and rte.lines[-1] == "exit_pc = i_00040a_pc;"
    assert aot_recomp._ccr_rw(0x007C) == (aot_recomp.FLAG_ALL, aot_recomp.FLAG_ALL)
    assert aot_recomp._ccr_rw(0x46DF) == (aot_recomp.FLAG_ALL, aot_recomp.FLAG_ALL)


def test_split_at_points_makes_each_static_test_point_a_block_entry() -> None:
    """EXP-0071: a block with a static test point inside becomes pieces that
    fall through to each other, each starting at a test point; the last keeps
    the targets. Self-loops are left whole."""
    code = [0x7001, 0x7002, 0x7003, 0x7004, 0x4E75]  # MOVEQ x4, RTS at $400
    rom = RomReader(_build_synthetic_rom(0x400, code))
    blocks = aot_recomp.build_blocks(rom, seeds=[0x400], max_insns=50)
    assert len(blocks) == 1
    split = aot_recomp.split_at_points(blocks, frozenset({0x400, 0x404, 0x406}))
    assert [(b.entry_pc, len(b.insns)) for b in split] == [(0x400, 2), (0x404, 1), (0x406, 2)]
    assert split[0].insns[-1].fallthrough and split[-1].insns[-1].op == 0x4E75
    loop = RomReader(_build_synthetic_rom(0x400, [0x7001, 0x7002, 0x66FA]))  # BNE.S $400
    looped = aot_recomp.build_blocks(loop, seeds=[0x400], max_insns=50)
    assert looped[0].is_self_loop
    assert aot_recomp.split_at_points(looped, frozenset({0x402})) == looped


def _call_rom() -> bytes:
    """A loop that calls a subroutine through a register (JSR (A4)), which
    returns with RTS: both are dynamic exits (EXP-0072)."""
    code = [
        0x207C, 0x00FF, 0x1000,  # $400 MOVEA.L #$FF1000,A0
        0x287C, 0x0000, 0x041A,  # $406 MOVEA.L #$41A,A4
        0x7E14,  # $40C MOVEQ #20,D7
        0x5280,  # $40E loop: ADDQ.L #1,D0
        0x4E94,  # $410 JSR (A4)
        0xD280,  # $412 ADD.L D0,D1
        0x51CF, 0xFFF8,  # $414 DBRA D7,loop
        0x4AFC,  # $418 ILLEGAL
        0x30C0,  # $41A sub: MOVE.W D0,(A0)+
        0xB382,  # $41C EOR.L D1,D2
        0x4E75,  # $41E RTS
    ]
    return _build_synthetic_rom(0x400, code)


def test_read_edges_drops_comments_and_light_edges() -> None:
    text = "# edge profile\n000410 00041A 5000\n00041A 000412 999\n\n00040E 000410 7000\n"
    assert aot_recomp.read_edges(text) == [(7000, 0x40E, 0x410), (5000, 0x410, 0x41A)]
    assert aot_recomp.read_edges(text, min_count=1) == [
        (7000, 0x40E, 0x410), (5000, 0x410, 0x41A), (999, 0x41A, 0x412)]


def test_merge_regions_joins_along_edges_within_size_and_kind() -> None:
    """EXP-0072: heaviest edges first, while the joined regions stay within
    the size limit and are both hot or both cold; joined edges come back as
    the source block's in-region targets."""
    rom = RomReader(_call_rom())
    aot_recomp._ROM_SIZE[0] = rom.size
    blocks = aot_recomp.build_blocks(rom, seeds=[0x400, 0x41A], max_insns=50)
    entries = [b.entry_pc for b in blocks]
    assert {0x40E, 0x412, 0x41A} <= set(entries)
    singles = [[i] for i in range(len(blocks))]
    size = {b.entry_pc: len(b.insns) for b in blocks}
    edges = [(9, 0x40E, 0x41A), (5, 0x41A, 0x412), (1, 0x412, 0x400)]
    regions, targets = aot_recomp.merge_regions(singles, blocks, edges, max_insns=1000)
    assert sorted(bi for m in regions for bi in m) == list(range(len(blocks)))
    joined = next(m for m in regions if entries.index(0x41A) in m)
    assert {entries.index(0x40E), entries.index(0x412), entries.index(0x400)} <= set(joined)
    assert targets == {0x40E: [0x41A], 0x41A: [0x412], 0x412: [0x400]}
    # Too small a limit joins only what fits.
    limit = size[0x40E] + size[0x41A]
    regions, targets = aot_recomp.merge_regions(singles, blocks, edges, max_insns=limit)
    assert targets == {0x40E: [0x41A]}
    # Hot and cold blocks stay apart.
    hot = [b.entry_pc != 0x41A for b in blocks]
    regions, targets = aot_recomp.merge_regions(singles, blocks, edges, max_insns=1000, hot=hot)
    assert 0x40E not in targets and 0x41A not in targets
    for members in regions:
        assert len({hot[bi] for bi in members}) == 1


@pytest.mark.parametrize("hot_insns", [None, 4])
def test_edge_merged_regions_match_interpreter(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch, hot_insns: int | None
) -> None:
    """With one block per region joined along an edge profile that names
    every pair of blocks (EXP-0072), the merged regions test their profiled
    targets before the lookup, and transfer code still ends every run as the
    interpreter does. Without edges the output is unchanged; --edge-profile
    marks the dynamic exits."""
    build = aot_recomp.build_regions
    monkeypatch.setattr(
        aot_recomp, "build_regions",
        lambda blocks, kernels=None, hot=None: build(blocks, max_insns=1, kernels=kernels, hot=hot),
    )
    rom_bytes = _call_rom()
    plain, _ = generate_aot_c(rom_bytes, seeds=[0x41A], max_insns=200, timing="transfer", hot_insns=hot_insns)
    assert generate_aot_c(rom_bytes, seeds=[0x41A], max_insns=200, timing="transfer", hot_insns=hot_insns,
                          edges=[])[0] == plain
    rom = RomReader(rom_bytes)
    aot_recomp._ROM_SIZE[0] = rom.size
    blocks = aot_recomp.build_blocks(rom, seeds=[0x400, 0x41A], max_insns=200)
    entries = sorted(b.entry_pc for b in blocks)
    assert {0x412, 0x41A} <= set(entries)
    edges = [(1000, s, d) for s in entries for d in entries]
    c_src, _ = generate_aot_c(rom_bytes, seeds=[0x41A], max_insns=200, timing="transfer", hot_insns=hot_insns,
                              edges=edges)
    assert c_src.count("static uint32_t rgn_") < plain.count("static uint32_t rgn_")
    if hot_insns is None:
        # The RTS goes straight to the return address in its region.
        assert "if (exit_pc == 0x00000412u) goto blk_000412;" in c_src
    slices = [*range(1, 65), 90, 200, 5000, 0]
    _run_bulk_harness(tmp_path, rom_bytes, c_src, slices, timing="transfer", seeds=[0x41A])
    marked, _ = generate_aot_c(rom_bytes, seeds=[0x41A], max_insns=200, timing="transfer", hot_insns=hot_insns,
                               edge_profile=True)
    assert "AOT_EDGE_SRC(0x" in marked and "AOT_EDGE_NOTE(exit_pc);" in marked
    _run_bulk_harness(tmp_path, rom_bytes, marked, slices, timing="transfer", seeds=[0x41A])
