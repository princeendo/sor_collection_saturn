"""Synthetic tests for the per-frame WRAM trace comparator."""

from __future__ import annotations

import argparse
from pathlib import Path

import pytest

from tools.host_ref.mdrt.wram_trace import (
    FRAME_SIZE,
    Range,
    Segment,
    align,
    diff_addresses,
    first_divergence,
    group_ranges,
    load_frames,
    main,
    mask_frame,
    parse_range,
)


def _frame(**writes: int) -> bytes:
    buf = bytearray(FRAME_SIZE)
    for key, value in writes.items():
        buf[int(key[1:], 16)] = value
    return bytes(buf)


def test_first_divergence_and_ranges() -> None:
    a = [_frame(), _frame(a10=1), _frame(a10=2, a11=3, a20=4)]
    b = [_frame(), _frame(a10=1), _frame(a10=2)]
    assert first_divergence(a, b) == 3
    assert first_divergence(a[:2], b[:2]) is None
    addrs = diff_addresses(a[2], b[2])
    assert addrs == [0x11, 0x20]
    assert group_ranges([1, 2, 3, 7]) == [Range(1, 4), Range(7, 8)]


def test_align_reports_frame_offsets() -> None:
    frames = [_frame(a0=i) for i in range(1, 7)]
    # B lags A by one frame from A frame 3 onward and has an unmatched frame.
    a = frames[:5]
    b = [frames[0], frames[1], _frame(a1=9), frames[2], frames[3]]
    assert align(a, b, window=2) == [
        Segment(1, 2, 0),
        Segment(3, 4, 1),
        Segment(5, 5, None),
    ]


def test_exclude_masks_ranges() -> None:
    r = parse_range("10-11")
    assert r == Range(0x10, 0x12)
    masked = mask_frame(_frame(a10=5, a12=6), [r])
    assert masked[0x10] == 0 and masked[0x12] == 6
    with pytest.raises(argparse.ArgumentTypeError):
        parse_range("20")


def test_cli_compare(tmp_path: Path, capsys: pytest.CaptureFixture[str]) -> None:
    a_path = tmp_path / "a.bin"
    b_path = tmp_path / "b.bin"
    a_path.write_bytes(_frame() + _frame(a5=1))
    b_path.write_bytes(_frame() + _frame(a5=2))
    assert len(load_frames(a_path)) == 2
    assert main(["compare", str(a_path), str(b_path)]) == 0
    out = capsys.readouterr().out
    assert "first divergence: frame 2 (1 bytes differ)" in out
    assert main(["compare", str(a_path), str(b_path), "--exclude", "5-5"]) == 0
    assert "first divergence: none" in capsys.readouterr().out
