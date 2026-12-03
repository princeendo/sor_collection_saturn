"""Synthetic unit tests for the routine ranking."""

from __future__ import annotations

from pathlib import Path

import pytest

from tools.host_ref.m68k.aot_recomp import RomReader
from tools.host_ref.m68k.hot_routines import (
    call_entries,
    format_table,
    main,
    rank_routines,
    read_counts,
)

# 000000 BSR.S $000006 / 000002 NOP / 000004 RTS / 000006 NOP / 000008 RTS
_ROM = bytes.fromhex("61044E714E754E714E75")
_COUNTS = {0: 10, 2: 10, 4: 10, 6: 30, 8: 30}


def test_call_entries_finds_the_bsr_target() -> None:
    assert call_entries(RomReader(_ROM), _COUNTS) == {6}


def test_rank_routines_groups_by_entry_and_orders_by_executions() -> None:
    routines = rank_routines(RomReader(_ROM), _COUNTS)
    assert [(r.entry, r.executed, r.distinct, r.calls) for r in routines] == [
        (6, 60, 2, 30),
        (0, 30, 3, 0),
    ]
    assert (routines[0].first, routines[0].last) == (6, 8)


def test_rank_routines_leaves_out_skipped_addresses() -> None:
    routines = rank_routines(RomReader(_ROM), _COUNTS, skip=[6, 8])
    assert [(r.entry, r.executed) for r in routines] == [(0, 30)]


def test_format_table_reports_share_and_running_share() -> None:
    lines = format_table(rank_routines(RomReader(_ROM), _COUNTS), top=1)
    assert lines[0] == "executed 90 instructions in 2 routines"
    expected = "000006 share  66.7% cum  66.7% insns    2 calls       30"
    assert lines[1].startswith(expected)
    assert len(lines) == 2


def test_read_counts_accepts_two_or_three_fields(tmp_path: Path) -> None:
    path = tmp_path / "counts.txt"
    path.write_text("000006 30 12\n\n000008 30\n", encoding="ascii")
    assert read_counts(path) == {6: 30, 8: 30}


def test_read_counts_rejects_a_short_line(tmp_path: Path) -> None:
    path = tmp_path / "counts.txt"
    path.write_text("000006\n", encoding="ascii")
    with pytest.raises(ValueError):
        read_counts(path)


def test_main_prints_the_table(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    rom = tmp_path / "rom.bin"
    rom.write_bytes(_ROM)
    counts = tmp_path / "counts.txt"
    text = "".join(f"{pc:06X} {n}\n" for pc, n in _COUNTS.items())
    counts.write_text(text, encoding="ascii")
    assert main([str(rom), str(counts), "--skip", "000002", "--top", "5"]) == 0
    out = capsys.readouterr().out.splitlines()
    assert out[0] == "executed 80 instructions in 2 routines"
    assert out[2].startswith("000000 share  25.0% cum 100.0% insns    2")
