"""Synthetic unit tests for the relaxed-timing distance report."""

from __future__ import annotations

from pathlib import Path

import pytest

from tools.mdrt.timing_distance import (
    FRAME_SIZE,
    frame_rates,
    lag_frames_by_window,
    parse_summary,
    read_stats,
    reference_rate,
    speed_limit_failures,
    wram_diff_frames,
)


def test_reference_rate_is_total_delay_over_total_insn_cycles() -> None:
    stats = [(1, 150, 10000, 0), (2, 150, 10000, 0)]
    assert reference_rate(stats) == pytest.approx(0.015)


def test_frame_rates_skip_zero_insn_cycles() -> None:
    rates = frame_rates([(1, 150, 10000, 0), (2, 5, 0, 1), (3, 300, 10000, 0)])
    assert rates == pytest.approx([0.015, 0.03])


def test_speed_limit_failures_report_frame_numbers() -> None:
    mode = [(1, 150, 10000, 0), (2, 210, 10000, 0)]
    assert speed_limit_failures(mode, 0.015) == [2]
    assert speed_limit_failures([(1, 150, 10000, 0), (2, 190, 10000, 0)], 0.015) == []


def test_speed_limit_skips_empty_frames() -> None:
    assert speed_limit_failures([(1, 999, 0, 0)], 0.015) == []


def _trace(*fill: int) -> bytes:
    return b"".join(bytes([f]) * FRAME_SIZE for f in fill)


def test_wram_diff_frames_are_one_based() -> None:
    assert wram_diff_frames(_trace(1, 2, 3), _trace(1, 9, 3)) == [2]
    assert wram_diff_frames(_trace(1, 2), _trace(1, 2)) == []


def test_wram_diff_frames_reject_unequal_length() -> None:
    with pytest.raises(ValueError):
        wram_diff_frames(_trace(1, 2, 3), _trace(1, 2))


def test_lag_frames_by_window() -> None:
    stats = [(1, 0, 0, 1), (2, 0, 0, 0), (3, 0, 0, 1)]
    assert lag_frames_by_window(stats, [2, 3]) == [1, 1]


def test_read_stats_and_parse_summary(tmp_path: Path) -> None:
    path = tmp_path / "timing.stats"
    path.write_text("1 2 3 0\n2 4 5 1\n")
    assert read_stats(path) == [(1, 2, 3, 0), (2, 4, 5, 1)]
    summary = parse_summary(
        "mdrt ntsc-u, 2580 frames, 100 insns, 200 cycles, vdp=0CC2B1CC, "
        "timing=transfer, faulted=0, lateness_max=422, irq_lost=0\n"
    )
    assert summary["faulted"] == "0"
    assert summary["lateness_max"] == "422"
    assert summary["insns"] == "100"
