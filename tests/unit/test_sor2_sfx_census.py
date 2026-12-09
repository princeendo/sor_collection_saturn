"""Synthetic tests of the INV-003 effect census (no cartridge needed)."""

from __future__ import annotations

import struct

from tools.audio import sor2_sfx_census as sc

F = sc.FRAME_MCLK


def test_table_entry_reads_priority_and_slots() -> None:
    rom = bytearray(sc.TABLE + 0x1000)
    hdr = sc.TABLE + 0x200
    struct.pack_into(">I", rom, sc.TABLE + 4 * 0x21, 0x200)
    rom[hdr + 9] = 5
    for at in sc.SLOTS.values():
        rom[hdr + at] = at  # sequence offset from +9 = the slot's own offset
    row = sc.table_entry(bytes(rom), 0x21)
    assert row is not None and row["priority"] == 5
    assert (
        row["fm"] == f"${hdr + 9 + 0x12:06X}" and row["psg"] == f"${hdr + 9 + 0x16:06X}"
    )
    assert sc.table_entry(bytes(rom), 0x22) is None


def test_channels_reads_key_ons_and_psg_volumes() -> None:
    ev = [
        (0, 0, 0x28),
        (0, 1, 0xF2),
        (0, 0, 0x28),
        (0, 1, 0xF5),
        (0, 0, 0x28),
        (0, 1, 0x02),
        (0, 4, 0xD3),
        (0, 4, 0xFF),
        (0, 4, 0xF0),
    ]
    got = sc.channels(ev)
    assert got["fm_channels"] == [
        3,
        5,
    ]  # $F2: channel 3; $F5: part 2 channel 2; $02: a key-off
    assert got["psg_channels"] == [
        3,
        "noise",
    ]  # $D3 tone 3 on; $FF noise off; $F0 noise on


def test_audible_and_summary() -> None:
    assert sc.audible([0, 40, 0, 0], [0, 0, 33, 0]) == 3
    assert sc.audible([sc.SILENCE] * 4, [0] * 4) == 0
    inject = 100
    ev = [(5 * F, 0, 0x28), ((inject - 1) * F, 0, 0x28), ((inject + 10) * F, 4, 0x9F)]
    s = sc.summarise(ev, inject)
    assert (s["fm_writes"], s["psg_writes"], s["last_write_frame"], s["ends"]) == (
        1,
        1,
        10,
        True,
    )
    assert not sc.summarise([((inject + sc.WINDOW_FRAMES) * F, 4, 0x9F)], inject)[
        "ends"
    ]
