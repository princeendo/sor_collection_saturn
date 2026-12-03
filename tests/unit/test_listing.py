"""Synthetic unit tests for the 68000 listing tool (EXP-0043)."""

from __future__ import annotations

from pathlib import Path

import pytest

from tools.host_ref.m68k.listing import listing, main, read_counts

# MOVEQ #5,D0; RTS; an undecodable word; MOVE.W $FC14.W,D0
CODE = bytes.fromhex("7005 4e75 ffff 3038 fc14")


def test_listing_gives_words_cycles_and_c() -> None:
    lines = list(listing(CODE, 0, 8))
    assert len(lines) == 4
    assert lines[0].startswith("000000 7005 ")
    assert lines[0].split()[2] == "4"
    assert "cpu->d[0] = 0x00000005u" in lines[0]
    assert lines[1].startswith("000002 4E75 ")
    assert lines[1].split()[2] == "16"
    assert lines[2] == "000004 ?? FFFF"
    assert lines[3].startswith("000006 3038 FC14 ")
    assert "0x0FC14u" in lines[3]


def test_listing_stops_at_last_and_aligns_first() -> None:
    lines = list(listing(CODE, 1, 2))
    assert [line[:6] for line in lines] == ["000000", "000002"]


def test_listing_shows_counts() -> None:
    lines = list(listing(CODE, 0, 2, {0: 7}))
    assert lines[0].startswith("000000 [        7] 7005")
    assert lines[1].startswith("000002 [        0] 4E75")


def test_listing_rejects_a_reversed_range() -> None:
    with pytest.raises(ValueError):
        list(listing(CODE, 4, 2))


def test_read_counts_and_main(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    rom = tmp_path / "rom.bin"
    rom.write_bytes(CODE)
    counts = tmp_path / "pcs.txt"
    counts.write_text("000002 3 1\n\n000000 7 1\n")
    assert read_counts(counts) == {0: 7, 2: 3}
    assert main([str(rom), "0", "2", "--counts", str(counts)]) == 0
    out = capsys.readouterr().out.splitlines()
    assert out[0].startswith("000000 [        7] 7005")
    assert out[1].startswith("000002 [        3] 4E75")


def test_read_counts_rejects_a_short_line(tmp_path: Path) -> None:
    counts = tmp_path / "pcs.txt"
    counts.write_text("000002\n")
    with pytest.raises(ValueError):
        read_counts(counts)
