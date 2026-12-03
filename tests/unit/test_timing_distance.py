"""Synthetic unit tests for the relaxed-timing distance report."""

from __future__ import annotations

from pathlib import Path

import pytest

from tools.host_ref.mdrt.timing_distance import (
    FRAME_SIZE,
    frame_rates,
    lag_frames_by_window,
    main,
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


def _summary(timing: str, extra: str = "") -> str:
    return (
        f"mdrt ntsc-u, 3 frames, 9 insns, 9 cycles, vdp=00000000, "
        f"timing={timing}, faulted=0{extra}\n"
    )


def _run_dir(path: Path, summary: str, frames: int = 3, lag_last: int = 0) -> Path:
    path.mkdir()
    (path / "run.out").write_text(summary)
    lines = [
        f"{i} 150 10000 {lag_last if i == frames else 0}" for i in range(1, frames + 1)
    ]
    (path / "timing.stats").write_text("\n".join(lines) + "\n")
    (path / "wram.trace").write_bytes(bytes(FRAME_SIZE * frames))
    return path


def _run_main(
    tmp_path: Path,
    capsys: pytest.CaptureFixture[str],
    mode_summary: str,
    mode_frames: int = 3,
) -> tuple[int, str]:
    exact = _run_dir(tmp_path / "exact", _summary("exact"))
    mode = _run_dir(tmp_path / "mode", mode_summary, frames=mode_frames)
    status = main(["--exact", str(exact), "--mode", str(mode), "--windows", "2,3"])
    return status, capsys.readouterr().out


def test_clean_synthetic_runs_pass(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    status, out = _run_main(tmp_path, capsys, _summary("bulk", ", lateness_max=0"))
    assert status == 0
    assert "All limits pass." in out


def test_truncated_mode_run_fails(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    status, out = _run_main(
        tmp_path, capsys, _summary("bulk", ", lateness_max=0"), mode_frames=2
    )
    assert status == 1
    assert "FAIL health: mode run has 2 frames, expected 3" in out


def test_missing_lateness_fails(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    status, out = _run_main(tmp_path, capsys, _summary("bulk"))
    assert status == 1
    assert "FAIL health: mode summary lacks lateness_max" in out


def test_missing_irq_lost_fails_in_transfer(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    status, out = _run_main(tmp_path, capsys, _summary("transfer", ", lateness_max=0"))
    assert status == 1
    assert "FAIL health: mode summary lacks irq_lost" in out
