"""Synthetic tests for the EXP-0028 audio tools."""

from __future__ import annotations

import struct

import pytest

from tools.audio.audio_bench_dump import parse
from tools.audio.sound_window import FRAME_MCLK, SAMPLE_MCLK, pack
from tools.audio.sound_window import parse as parse_log


def _records(data: bytes) -> list[tuple[int, int, int]]:
    count = (len(data) - 20) // 4
    words = struct.unpack(f">{count}I", data[20:])
    return [(w >> 12, (w >> 8) & 7, w & 0xFF) for w in words]


def test_window_keeps_the_last_register_values_and_rebases_times() -> None:
    log = parse_log(
        [
            "100 0 B0",  # part I $B0 = 07, later 32
            "101 1 07",
            "200 0 B0",
            "201 1 32",
            "300 0 28",  # key-on: not carried over
            "301 1 F0",
            "400 2 B4",  # part II $B4 = C0
            "401 3 C0",
            "500 4 90",  # PSG latch tone 0 volume
            f"{FRAME_MCLK + 2 * SAMPLE_MCLK} 0 A4",
            f"{FRAME_MCLK + 2 * SAMPLE_MCLK + 5} 5 80",
            f"{2 * FRAME_MCLK} 0 22",  # past the window
        ]
    )
    data = pack(log, 2, 2)
    assert data[:4] == b"SND1"
    first, last, pre, count = struct.unpack(">IIII", data[4:20])
    assert (first, last) == (2, 2)
    records = _records(data)
    assert len(records) == pre + count
    assert records[:pre] == [
        (0, 0, 0xB0),
        (0, 1, 0x32),
        (0, 2, 0xB4),
        (0, 3, 0xC0),
        (0, 4, 0x90),
    ]
    assert records[pre:] == [(2, 0, 0xA4), (2, 5, 0x80)]


def test_audio_dump_parses_fields_and_rejects_other_images() -> None:
    body = b"SAB1" + struct.pack(">HHI", 2, 4, 0xB820BA8D)
    body += struct.pack(">4H", 100, 20, 3, 2) + struct.pack(">4H", 200, 21, 3, 2)
    digest, rows = parse(body.ljust(32768, b"\0"))
    assert digest == 0xB820BA8D
    assert rows == [(100, 20, 3, 2), (200, 21, 3, 2)]
    with pytest.raises(ValueError, match="no SAB1"):
        parse(b"BackUpRam Format".ljust(32768, b"\0"))
