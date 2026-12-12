"""Tests for deriving AOT entry points from instruction traces."""

from __future__ import annotations

import struct
from pathlib import Path

from tools.host_ref.m68k.aot_recomp import RomReader
from tools.host_ref.m68k.profile_entries import entries_from_trace


def test_non_sequential_arrivals_become_entries() -> None:
    rom = bytearray(b"\x4e\x71" * 0x800)  # NOP-filled
    # 0x400 MOVEQ #0,D0; 0x402 BRA.S 0x410; 0x410 NOP; 0x412 MOVE to SR (fallback)
    struct.pack_into(">HHH", rom, 0x400, 0x7000, 0x600C, 0x4E71)
    struct.pack_into(">HH", rom, 0x412, 0x46FC, 0x2700)
    trace = ["F 1", "000400 0", "000402 1", "000410 2", "000412 3"]
    trace += ["000416 4", "000418 5"]
    counts = entries_from_trace(RomReader(bytes(rom)), trace, set())
    # 0x400 starts the trace, 0x410 is a branch target, and 0x416 follows a
    # fallback instruction whose length the translator cannot decode.
    assert counts == {0x400: 2, 0x410: 2, 0x416: 2}


def test_skipped_addresses_are_dropped() -> None:
    rom = bytes(b"\x4e\x71" * 0x800)
    trace = ["000400 0", "000402 1"]
    counts = entries_from_trace(RomReader(rom), trace, {0x400, 0x402})
    assert counts == {}


def test_not_taken_branch_fallthrough_becomes_entry() -> None:
    rom = bytearray(b"\x4e\x71" * 0x800)  # NOP-filled
    # 0x400 MOVEQ #0,D0; 0x402 BNE.S 0x410
    # (not taken -> falls through to 0x404 NOP; 0x406 NOP)
    struct.pack_into(">HH", rom, 0x400, 0x7000, 0x660C)
    trace = ["F 1", "000400 0", "000402 1", "000404 2", "000406 3"]
    counts = entries_from_trace(RomReader(bytes(rom)), trace, set())
    assert counts == {0x400: 2, 0x404: 2}


def test_cli_skip_replaces_defaults_and_reads_lines(tmp_path: Path) -> None:
    """--skip replaces the first game's default skips; a trace file is read
    line by line (EXP-0047)."""
    from tools.host_ref.m68k.profile_entries import main

    rom = bytearray(b"\x4e\x71" * 0x10000)  # NOP-filled, past the default skips
    rom_path = tmp_path / "rom.bin"
    rom_path.write_bytes(bytes(rom))
    trace = tmp_path / "trace.txt"
    trace.write_text("F 1\n001A4E 0\n001A52 1\n01050C 2\n01050E 3\n", encoding="utf-8")
    out = tmp_path / "profile.txt"
    assert (
        main(
            [
                str(rom_path),
                str(trace),
                "--output",
                str(out),
                "--skip",
                "001A4E",
                "--skip",
                "001A52",
            ]
        )
        == 0
    )
    lines = out.read_text(encoding="utf-8").splitlines()[1:]
    # The given addresses are dropped; the first game's poll at $01050C,
    # skipped by default, is now an entry.
    assert lines == ["01050C 2"]
