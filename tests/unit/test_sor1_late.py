"""sor1_late.py: a check build's late table, joined with the cartridge's ticks."""

import struct
from pathlib import Path

import pytest

from tools.saturn.sor1_late import ROW, byte_of, join, rows
from tools.saturn.sor2_slice_probe import HIGH_WRAM_SIZE, _swap16

ROW2 = (2, 7014, 3, 351, 0, 0, 3507, 0, 0x16, 0, 1, 0b10100)


def ram(
    table: list[tuple[int, ...]], late: int, own: int = 0x06000100, room: int = 1
) -> bytes:
    head = b"S1LATE01" + struct.pack(">3I", own, late, room)
    return bytes(0x100) + head + b"".join(ROW.pack(*r) for r in table) + bytes(200)


def test_rows_joined_with_the_cartridges_tick() -> None:
    time = ["1 0 1", "2 0 2", "3 63920 127840", "4 0 4"]
    regs = ["1 0474", "2 0434", "3 0474", "4 0474"]
    (row,) = join(rows(ram([ROW2], 1)), time, ["1 57", "2 0", "3 0", "4 0"], regs)
    assert (row["tick"], row["mode"], row["frames"]) == (2, "16", 3)
    assert (row["logic"], row["sound"], row["build"]) == (200, 10, 100)
    assert (row["cartridge_frames"], row["cartridge_display"]) == ("1.50", 0)
    assert (row["cartridge_lit_before"], row["list_dropped"]) == ("57", 1)
    assert row["intback_wait_in"] == "logic+build"


@pytest.mark.parametrize(
    "blob", [ram([ROW2, (3, *ROW2[1:])], 2), ram([ROW2], 1, own=0x06000104), bytes(400)]
)
def test_an_overrun_or_absent_table_is_refused(blob: bytes) -> None:
    with pytest.raises(ValueError):
        rows(blob)


@pytest.mark.parametrize("swapped", [False, True])
def test_the_byte_at_a_symbol(tmp_path: Path, swapped: bool) -> None:
    wram = bytearray(HIGH_WRAM_SIZE)
    wram[0x100:0x108] = b"S1LATE01"
    wram[0x42] = 1
    blob = _swap16(bytes(wram)) if swapped else bytes(wram)
    (tmp_path / "s").write_text("06000043 b _mode_b\n06000042 b _mode\n")
    state = {"MAIN": {"small": b"S1LATE01", "WorkRAMH": blob}}
    assert byte_of(state, tmp_path / "s", "_mode") == 1
    with pytest.raises(ValueError):
        byte_of(state, tmp_path / "s", "_mod")
