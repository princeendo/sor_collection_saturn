"""Synthetic tests for the static test point table (EXP-0035)."""

from __future__ import annotations

import struct
from pathlib import Path

import pytest

from tools.host_ref.m68k.test_points import main, worst_cycles
from tools.host_ref.m68k.test_points import test_points as find_points

ENTRY = 0x400
NOP, RTS, ILLEGAL = 0x4E71, 0x4E75, 0x4AFC


def _rom(code: list[int], extra: dict[int, list[int]] | None = None) -> bytes:
    """An 8 KiB ROM of ILLEGAL words with `code` at ENTRY, the reset vector
    pointing there and no other vector inside the ROM."""
    rom = bytearray(struct.pack(">H", ILLEGAL) * 0x1000)
    struct.pack_into(">II", rom, 0, 0x00FFF000, ENTRY)
    for i in range(2, 64):
        struct.pack_into(">I", rom, i * 4, 0x00FF0000)
    for at, words in {ENTRY: code, **(extra or {})}.items():
        for i, w in enumerate(words):
            struct.pack_into(">H", rom, at + 2 * i, w)
    return bytes(rom)


def test_long_nop_run_gets_one_point_at_the_26th_nop() -> None:
    # 25 NOPs reach 100 cycles; the 26th would pass the limit.
    rom = _rom([NOP] * 30 + [RTS])
    assert find_points(rom, [], 100) == [ENTRY + 2 * 25]


def test_short_run_gets_none() -> None:
    assert find_points(_rom([NOP] * 10 + [RTS]), [], 100) == []


def test_single_long_instruction_gets_none() -> None:
    # DIVU.W D1,D0: 140 cycles worst case. An instruction cannot be split.
    assert find_points(_rom([0x80C1, ILLEGAL]), [], 100) == []


def test_instruction_after_a_long_one_is_marked() -> None:
    assert find_points(_rom([0x80C1, RTS]), [], 100) == [ENTRY + 2]


def test_test_point_instruction_resets_the_count() -> None:
    # BRA.W to the next instruction (10 cycles) between two runs of 20 NOPs.
    rom = _rom([NOP] * 20 + [0x6000, 0x0002] + [NOP] * 20 + [RTS])
    assert find_points(rom, [], 100) == []


def test_walk_goes_through_interpreter_only_instructions() -> None:
    # MOVE #$2700,SR (left to the interpreter) is a test point; the run after
    # it is walked from zero. An idle poll's TST (12 cycles) is counted.
    after_sr = ENTRY + 2 * 22
    rom = _rom([NOP] * 20 + [0x46FC, 0x2700] + [NOP] * 30 + [RTS])
    assert find_points(rom, [], 100) == [after_sr + 2 * 25]
    poll = [0x4A38, 0xF000, 0x66FA]  # TST.B $FFF000.W ; BNE.S poll
    rom = _rom([NOP] * 22 + poll + [RTS])
    assert find_points(rom, [], 100) == [ENTRY + 2 * 22 + 4]


def test_every_entry_into_a_run_is_walked() -> None:
    # JSR $600, then 30 NOPs and RTS; $600 jumps to the 11th NOP. Each entry
    # is walked from zero and the marks are joined.
    first_nop = ENTRY + 6
    mid = first_nop + 2 * 10
    rts = first_nop + 2 * 30
    rom = _rom(
        [0x4EB9, 0x0000, 0x0600, *([NOP] * 30), RTS],
        {0x600: [0x4EF9, 0x0000, mid]},  # JMP mid
    )
    # From the top the 26th NOP is marked; from the middle 20 NOPs fit.
    assert find_points(rom, [], 100) == [first_nop + 2 * 25]
    # Limit 60. Top: the 16th NOP and the RTS (15 NOPs, then 16 cycles).
    # Middle: its 16th NOP, the top's 26th.
    assert find_points(rom, [], 60) == [first_nop + 2 * 15, first_nop + 2 * 25, rts]


def test_seeds_add_entries() -> None:
    rom = bytearray(_rom([RTS]))
    for i in range(40):
        struct.pack_into(">H", rom, 0x800 + 2 * i, NOP)
    struct.pack_into(">H", rom, 0x800 + 80, RTS)
    assert find_points(bytes(rom), [], 100) == []
    assert find_points(bytes(rom), [0x800], 100) == [0x800 + 2 * 25]


@pytest.mark.parametrize(
    ("words", "cycles"),
    [
        ([0x80C1], 140),  # DIVU.W D1,D0
        ([0x81C1], 158),  # DIVS.W D1,D0
        ([0x80D0], 144),  # DIVU.W (A0),D0: plus the effective address
        ([0xC0C1], 70),  # MULU.W D1,D0
        ([0xC1C1], 70),  # MULS.W D1,D0
        ([0xE36B], 132),  # LSL.W D1,D3
        ([0xE3AB], 134),  # LSL.L D1,D3
        ([0x6700 | 0x02], 10),  # BEQ.S
        ([0x6700, 0x0002], 12),  # BEQ.W
        ([0x51C8, 0x0002], 14),  # DBRA
        ([0x57C0], 6),  # SEQ D0
        ([0x0340], 8),  # BCHG D1,D0
        ([0x0380], 10),  # BCLR D1,D0
        ([0x48E7, 0xFFFE], 8 + 15 * 8),  # MOVEM.L D0-D7/A0-A6,-(A7): fixed
    ],
)
def test_worst_cycles(words: list[int], cycles: int) -> None:
    from tools.host_ref.m68k.aot_recomp import RomReader, decode_insn

    insn = decode_insn(RomReader(_rom([*words, RTS])), ENTRY)
    assert insn is not None
    assert worst_cycles(insn) == cycles


def test_cli_writes_sorted_c_table(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    rom = tmp_path / "rom.bin"
    rom.write_bytes(_rom([NOP] * 60 + [RTS]))
    profile = tmp_path / "profile.txt"
    profile.write_text("# PC COUNT\n000400 7\n", encoding="utf-8")
    assert main([str(rom), "--profile", str(profile), "--limit", "100"]) == 0
    out = capsys.readouterr().out
    assert "const uint32_t mdrt_test_points[] = {" in out
    assert "0x00000432u, 0x00000464u," in out
    assert "const uint32_t mdrt_test_point_count = 2u;" in out


def test_cli_empty_table_is_valid_c(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    rom = tmp_path / "rom.bin"
    rom.write_bytes(_rom([RTS]))
    assert main([str(rom)]) == 0
    out = capsys.readouterr().out
    assert "mdrt_test_points[] = { 0u };" in out
    assert "const uint32_t mdrt_test_point_count = 0u;" in out
