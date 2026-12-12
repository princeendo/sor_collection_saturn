"""Synthetic unit tests for the route load window and span conversion."""

from __future__ import annotations

from pathlib import Path

import pytest

from tools.host_ref.mdrt.route_load import (
    busiest_window,
    main,
    non_idle_per_frame,
    spans_to_c,
)


def test_busiest_window_returns_one_based_first_frame_and_mean() -> None:
    assert busiest_window([1, 1, 9, 9, 1], 2) == (3, 9.0)


def test_busiest_window_keeps_the_earliest_of_equal_windows() -> None:
    assert busiest_window([5, 5, 5], 1) == (1, 5.0)


def test_busiest_window_rejects_a_window_longer_than_the_data() -> None:
    with pytest.raises(ValueError):
        busiest_window([1, 2, 3], 4)


def test_busiest_window_rejects_a_non_positive_length() -> None:
    with pytest.raises(ValueError):
        busiest_window([1, 2, 3], 0)


def test_spans_to_c_gives_one_entry_per_span() -> None:
    assert spans_to_c("30:R 30:RB 12:S 60:-") == (
        "{ 30, MD_BTN_RIGHT }, { 30, MD_BTN_RIGHT | MD_BTN_B }, "
        "{ 12, MD_BTN_START }, { 60, 0 },"
    )


def test_spans_to_c_rejects_an_unknown_button() -> None:
    with pytest.raises(ValueError):
        spans_to_c("30:X")


def test_spans_to_c_rejects_a_malformed_span() -> None:
    with pytest.raises(ValueError):
        spans_to_c("R:30")


_HEADER = (
    "frame,insns,cycles,runs,aot_calls,idle_calls,step_calls,irqs,"
    "aot_insns,idle_insns,step_insns,vdp_data,vdp_ctrl,vdp_active,dma_bytes\n"
)


def _stats_file(tmp_path: Path, rows: list[tuple[int, int]]) -> Path:
    path = tmp_path / "stats.csv"
    lines = [_HEADER]
    for frame, (insns, idle) in enumerate(rows, start=1):
        lines.append(f"{frame},{insns},0,0,0,0,0,0,0,{idle},0,0,0,0,0\n")
    path.write_text("".join(lines), encoding="ascii")
    return path


def test_non_idle_per_frame_subtracts_idle_instructions(tmp_path: Path) -> None:
    path = _stats_file(tmp_path, [(10, 4), (20, 0)])
    assert non_idle_per_frame(path) == [6, 20]


def test_cli_prints_the_busiest_window(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    path = _stats_file(tmp_path, [(1, 0), (9, 0), (9, 0), (1, 0)])
    assert main([str(path), "--window", "2"]) == 0
    out = capsys.readouterr().out
    assert "busiest 2-frame window: frames 2-3, mean 9.0, max 9" in out


def test_cli_searches_from_a_given_frame(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    path = _stats_file(tmp_path, [(9, 0), (9, 0), (1, 0), (4, 0), (2, 0)])
    assert main([str(path), "--window", "2", "--from", "3", "--at", "1"]) == 0
    out = capsys.readouterr().out
    assert "busiest 2-frame window: frames 4-5, mean 3.0, max 4" in out
    assert "chosen 2-frame window: frames 1-2, mean 9.0, max 9" in out
