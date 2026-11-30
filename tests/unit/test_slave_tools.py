"""Tests for the EXP-0081 mode disc and slave record tools."""

import struct
from pathlib import Path

import pytest

from tools.saturn.slave_mode import SECTOR, mode_offsets, set_mode
from tools.saturn.slave_records import BLOCK_OFF, HEAD, MAGIC, STATS, parse, range_stats


def _iso(mode: bytes = b"A") -> bytes:
    sector = b"SLVMODE=" + mode + b"\0" * (SECTOR - 9)
    return b"\0" * SECTOR * 3 + sector + b"x" * SECTOR


def test_set_mode_changes_only_the_mode_byte() -> None:
    iso = _iso()
    out = set_mode(iso, "C")
    assert mode_offsets(iso) == [3 * SECTOR + 8]
    assert out[3 * SECTOR + 8] == ord("C")
    assert sum(a != b for a, b in zip(iso, out, strict=True)) == 1


def test_set_mode_rejects_bad_mode_and_missing_sector() -> None:
    with pytest.raises(ValueError):
        set_mode(_iso(), "D")
    with pytest.raises(ValueError):
        set_mode(b"\0" * SECTOR * 2, "B")


def test_magic_inside_a_sector_is_not_the_mode_file() -> None:
    iso = b"\0" * 100 + b"SLVMODE=A" + b"\0" * (2 * SECTOR - 109)
    assert mode_offsets(iso) == []


def _blob(values: dict[str, int], words: list[int], little: bool) -> bytes:
    order = "<" if little else ">"
    blob = bytearray(0x200000)
    rec_off = values["rec_off"]
    struct.pack_into(f"{order}{len(words)}H", blob, rec_off, *words)
    halves = []
    for name in HEAD + STATS:
        halves += [values.get(name, 0) >> 16, values.get(name, 0) & 0xFFFF]
    struct.pack_into(f"{order}{len(halves)}H", blob, BLOCK_OFF, *halves)
    return bytes(blob)


@pytest.mark.parametrize("little", [True, False])
def test_parse_reads_block_and_words(little: bool) -> None:
    words = [0xFFFF, 0xFF10, 0x0A05, 0x2003]
    values = {
        "magic": MAGIC,
        "mode": ord("C"),
        "signature": 0x51A7E001,
        "rec_off": 0x100,
        "rec_frames": len(words),
        "rebuilds": 2,
        "v1seq": 0xDEADBEEF,
    }
    run = parse(_blob(values, words, little))
    assert run.mode == "C"
    assert run.values["signature"] == 0x51A7E001
    assert run.values["v1seq"] == 0xDEADBEEF
    assert run.words == words


def test_range_stats_skips_unbuilt_and_skipped_frames() -> None:
    words = [0xFFFF, 0xFF10, 0x0A05, 0x2003]
    values = {"magic": MAGIC, "mode": ord("A"), "rec_off": 0x100, "rec_frames": 4}
    run = parse(_blob(values, words, True))
    s = range_stats(run, 1, 4)
    assert s["rebuilt"] == 2
    assert s["build_mean"] == (20 + 64) / 2
    assert s["min_mean"] == (10 + 6) / 2


def test_parse_without_block_raises() -> None:
    with pytest.raises(ValueError):
        parse(bytes(0x200000))


def test_ppm_round_trip_and_dark_share(tmp_path: Path) -> None:
    from tools.saturn.ppm_tools import dark_share, read_ppm, write_png

    width, height = 4, 50
    rgb = bytes([200, 200, 200]) * (width * 40) + bytes([0, 0, 0]) * (width * 10)
    path = tmp_path / "frame-000001.ppm"
    path.write_bytes(f"P6\n{width} {height}\n255\n".encode() + rgb)
    w, h, data = read_ppm(path)
    assert (w, h, data) == (width, height, rgb)
    assert dark_share(w, h, data) == 1.0  # rows 40-49 are the playfield checked
    assert dark_share(w, h, data, top=0) == 0.2
    write_png(tmp_path / "out.png", w, h, data)
    assert (tmp_path / "out.png").read_bytes()[:8] == b"\x89PNG\r\n\x1a\n"


def test_frame_compare_range_row() -> None:
    from tools.saturn.frame_compare import range_row
    from tools.saturn.frame_records import SKIPPED, Frame

    frames = [
        Frame(1, 2000, 100, 2100, 1),
        Frame(2, 4000, SKIPPED, 4000, 2),
        Frame(3, 3000, 300, 3300, 3),
    ]
    r = range_row(frames, 1, 3)
    assert r["refreshes"] == 6
    assert r["lost"] == 3
    assert r["step"] == 3000
    assert r["conv"] == 200
    assert r["skipped"] == 1
