"""Per-frame records of BENCH_FRAMES=1 runs, read from a Mednafen save state
(EXP-0067)."""

import gzip
import struct
from pathlib import Path

import pytest

from tools.saturn.frame_records import (
    episodes,
    parse_records,
    records_from_state,
    summary,
    windows,
)


def _records(
    rows: list[tuple[int, int, int, int]],
    little: bool = False,
    digest: int = 0x09530CF6,
) -> bytes:
    end = "<" if little else ">"
    head = struct.pack(
        end + "8H",
        0x5346,
        0x5231,
        len(rows) >> 16,
        len(rows) & 0xFFFF,
        digest >> 16,
        digest & 0xFFFF,
        0,
        0,
    )
    body = b"".join(struct.pack(end + "4H", *row) for row in rows)
    return (head + body).ljust(0x200000, b"\0")


def _state(sections: dict[str, dict[str, bytes]]) -> bytes:
    out = bytearray(b"MDFNSVST".ljust(32, b"\0"))
    for name, variables in sections.items():
        body = bytearray()
        for var, blob in variables.items():
            body += (
                bytes([len(var)]) + var.encode() + struct.pack("<I", len(blob)) + blob
            )
        out += name.encode().ljust(32, b"\0") + struct.pack("<I", len(body)) + body
    return bytes(out)


ROWS = [
    (3000, 200, 3250, 1),
    (9000, 300, 9400, 3),
    (3100, 0xFFFF, 3150, 1),
    (3000, 250, 3300, 1),
    (5000, 250, 5300, 2),
]


@pytest.mark.parametrize("little", [False, True])
def test_records_read_in_either_word_order(little: bool) -> None:
    digest, frames = parse_records(_records(ROWS, little))
    assert digest == 0x09530CF6
    assert [f.number for f in frames] == [1, 2, 3, 4, 5]
    assert frames[1].step == 9000 and frames[1].vblanks == 3


def test_state_gives_the_cartridge_upper_half(tmp_path: Path) -> None:
    state = _state(
        {
            "MAIN": {"WorkRAML": b"\1" * 64},
            "CART_EXTRAM": {"LO": b"\0" * 64, "HI": _records(ROWS)},
        }
    )
    path = tmp_path / "run.mca"
    path.write_bytes(gzip.compress(state))
    _, frames = records_from_state(path)
    assert len(frames) == 5


def test_missing_header_is_an_error() -> None:
    with pytest.raises(ValueError, match="SFR1"):
        parse_records(b"\0" * 64)


def test_windows_count_refreshes_and_skip_dropped_conversions() -> None:
    _, frames = parse_records(_records(ROWS))
    first, second = windows(frames, [2])
    assert (first["frames"], first["refreshes"], first["over"]) == (2, 4, 1)
    assert second["mean"] == (3100 + 3000 + 250 + 5000 + 250) // 3
    assert second["max"] == 5300


def test_episodes_join_close_slow_frames_and_rank_by_loss() -> None:
    _, frames = parse_records(_records(ROWS))
    (joined,) = episodes(frames, gap=5)
    assert (joined.first, joined.last, joined.lost, joined.worst.number) == (2, 5, 3, 2)
    apart = episodes(frames, gap=1)
    assert [(e.first, e.lost) for e in apart] == [(2, 2), (5, 1)]


def test_summary_mentions_speed_and_episodes() -> None:
    digest, frames = parse_records(_records(ROWS))
    text = summary(digest, frames, [], gap=30, top=5)
    assert "5 frames, work RAM digest 09530CF6" in text
    assert " 62.5%" in text  # 5 frames in 8 refreshes
    assert "1 slowdown episodes, 3 refreshes lost" in text


def test_partial_reads_records_before_the_header_is_written() -> None:
    blob = bytearray(_records(ROWS, little=True))
    blob[:16] = bytes(16)
    with pytest.raises(ValueError):
        parse_records(bytes(blob))
    digest, frames = parse_records(bytes(blob), partial=True)
    assert digest == 0 and len(frames) == 5 and frames[4].total == 5300
