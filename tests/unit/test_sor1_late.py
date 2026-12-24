"""sor1_late.py: a check build's late table, joined with the cartridge's ticks."""

import struct

import pytest

from tools.saturn.sor1_late import ROW, join, rows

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
