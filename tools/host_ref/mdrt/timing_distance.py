"""Measure how far a relaxed 68000 timing mode is from the exact mode.

Each run directory holds the files of one interpreter-build ``run_mdrt`` run:
``run.out`` (the summary line), ``wram.trace`` (64 KiB of work RAM per frame),
``timing.stats`` (``frame delay_cycles insn_cycles lag`` per frame) and the
``frame-*.ppm`` checkpoints. Frame numbers are 1-based. The report prints
Markdown and exits 1 when a limit fails.
"""

from __future__ import annotations

import argparse
import sys
from collections.abc import Sequence
from pathlib import Path

from tools.host_ref.mdrt.diff_ppm import compare_checkpoint_dirs

FRAME_SIZE = 0x10000
SPEED_TOLERANCE = 0.005
LATENESS_LIMIT = 100
WINDOW_CHANGE_LIMIT = 0.03
DEFAULT_WINDOWS = (360, 1100, 1920, 2580)

# One frame: (frame, delay_cycles, insn_cycles, lag).
Stat = tuple[int, int, int, int]


def read_stats(path: Path) -> list[Stat]:
    """Read a ``--timing-stats`` file."""
    out: list[Stat] = []
    for line in path.read_text().splitlines():
        if line.strip():
            frame, delay, insn, lag = (int(t) for t in line.split())
            out.append((frame, delay, insn, lag))
    return out


def parse_summary(text: str) -> dict[str, str]:
    """Split the summary line into ``key=value`` fields and ``N key`` fields."""
    fields: dict[str, str] = {}
    for part in text.strip().split(", ")[1:]:
        if "=" in part:
            key, _, value = part.partition("=")
            fields[key] = value
        else:
            number, _, key = part.partition(" ")
            fields[key] = number
    return fields


def frame_rates(stats: Sequence[Stat]) -> list[float]:
    """Delay cycles per instruction cycle of each frame; empty frames are skipped."""
    return [delay / insn for _, delay, insn, _ in stats if insn != 0]


def reference_rate(stats: Sequence[Stat]) -> float:
    """Total delay cycles over total instruction cycles."""
    return sum(s[1] for s in stats) / sum(s[2] for s in stats)


def speed_limit_failures(
    mode: Sequence[Stat], reference: float, tolerance: float = SPEED_TOLERANCE
) -> list[int]:
    """Frames whose rate is more than ``tolerance`` from ``reference``."""
    return [
        frame
        for frame, delay, insn, _ in mode
        if insn != 0 and abs(delay / insn - reference) > tolerance
    ]


def wram_diff_frames(exact: bytes, mode: bytes) -> list[int]:
    """Frames (1-based) whose 64 KiB of work RAM differ between two traces."""
    if len(exact) != len(mode):
        raise ValueError(f"trace lengths differ: {len(exact)} and {len(mode)}")
    if len(exact) % FRAME_SIZE:
        raise ValueError(f"trace size {len(exact)} is not a multiple of 64 KiB")
    return [
        i // FRAME_SIZE + 1
        for i in range(0, len(exact), FRAME_SIZE)
        if exact[i : i + FRAME_SIZE] != mode[i : i + FRAME_SIZE]
    ]


def _window_of(frame: int, window_ends: Sequence[int]) -> int | None:
    for i, end in enumerate(window_ends):
        if frame <= end:
            return i
    return None


def lag_frames_by_window(
    stats: Sequence[Stat], window_ends: Sequence[int]
) -> list[int]:
    """Lag frames in each window; window i covers frames after the previous end."""
    out = [0] * len(window_ends)
    for frame, _, _, lag in stats:
        i = _window_of(frame, window_ends)
        if i is not None and lag:
            out[i] += 1
    return out


def insn_cycles_by_window(
    stats: Sequence[Stat], window_ends: Sequence[int]
) -> list[int]:
    """Instruction cycles in each window."""
    out = [0] * len(window_ends)
    for frame, _, insn, _ in stats:
        i = _window_of(frame, window_ends)
        if i is not None:
            out[i] += insn
    return out


def window_sizes(window_ends: Sequence[int]) -> list[int]:
    """Frames in each window."""
    starts = [0, *window_ends[:-1]]
    return [end - start for start, end in zip(starts, window_ends, strict=True)]


def _span(values: Sequence[float]) -> str:
    return f"{min(values):.5f} / {max(values):.5f}"


def _ranges(frames: Sequence[int], limit: int = 12) -> str:
    shown = ", ".join(str(f) for f in frames[:limit])
    return shown + (", ..." if len(frames) > limit else "")


def build_report(
    exact_dir: Path,
    mode_dir: Path,
    window_ends: Sequence[int],
    reference_stats: Path | None = None,
) -> tuple[str, list[str]]:
    """Return the Markdown report and the list of failed limits."""
    exact_stats = read_stats(exact_dir / "timing.stats")
    mode_stats = read_stats(mode_dir / "timing.stats")
    exact_sum = parse_summary((exact_dir / "run.out").read_text())
    mode_sum = parse_summary((mode_dir / "run.out").read_text())
    ref_stats = read_stats(reference_stats) if reference_stats else exact_stats
    reference = reference_rate(ref_stats)
    failures: list[str] = []

    expected = window_ends[-1]
    for name, stats in (("exact", exact_stats), ("mode", mode_stats)):
        if len(stats) != expected:
            failures.append(
                f"health: {name} run has {len(stats)} frames, expected {expected}"
            )
    if failures:
        return "\n".join(f"FAIL {f}" for f in failures), failures
    for field in ("lateness_max", "irq_lost"):
        needed = mode_sum.get("timing") == "transfer" or (
            field == "lateness_max" and mode_sum.get("timing") != "exact"
        )
        if needed and field not in mode_sum:
            failures.append(f"health: mode summary lacks {field}")

    diff_frames = wram_diff_frames(
        (exact_dir / "wram.trace").read_bytes(), (mode_dir / "wram.trace").read_bytes()
    )
    exact_rates = frame_rates(exact_stats)
    mode_rates = frame_rates(mode_stats)
    bad_speed = speed_limit_failures(mode_stats, reference)
    if bad_speed:
        failures.append(f"speed: {len(bad_speed)} frames outside {SPEED_TOLERANCE}")
    exact_bad_speed = speed_limit_failures(exact_stats, reference)

    rows: list[tuple[str, str, str]] = [
        (
            "reference rate (delay / insn cycles)",
            f"{reference:.5f}",
            f"{reference:.5f}",
        ),
        (
            "mean rate (total delay / total insn cycles)",
            f"{reference_rate(exact_stats):.5f}",
            f"{reference_rate(mode_stats):.5f}",
        ),
        ("min / max frame rate", _span(exact_rates), _span(mode_rates)),
        (
            f"frames outside the speed limit (+-{SPEED_TOLERANCE})",
            f"{len(exact_bad_speed)} (not a limit)",
            f"{len(bad_speed)}" + (f": {_ranges(bad_speed)}" if bad_speed else ""),
        ),
        (
            "first differing work RAM frame / count",
            "-",
            f"{diff_frames[0]} / {len(diff_frames)}" if diff_frames else "none / 0",
        ),
    ]

    sizes = window_sizes(window_ends)
    exact_cyc = insn_cycles_by_window(exact_stats, window_ends)
    mode_cyc = insn_cycles_by_window(mode_stats, window_ends)
    for end, e, m in zip(window_ends, exact_cyc, mode_cyc, strict=True):
        change = (m - e) / e if e else 0.0
        mark = " **over 3%**" if abs(change) > WINDOW_CHANGE_LIMIT else ""
        shown = f"{m} ({change * 100:+.3f}%){mark}"
        rows.append((f"insn cycles to frame {end}", f"{e}", shown))

    exact_lag = lag_frames_by_window(exact_stats, window_ends)
    mode_lag = lag_frames_by_window(mode_stats, window_ends)
    for end, size, e, m in zip(window_ends, sizes, exact_lag, mode_lag, strict=True):
        rows.append((f"lag frames to frame {end} (of {size})", f"{e}", f"{m}"))
    if exact_lag[-1] >= sizes[-1]:
        failures.append("health: exact run's last window is all lag")
    if mode_lag[-1] >= sizes[-1]:
        failures.append("health: mode run's last window is all lag")

    ppm = compare_checkpoint_dirs(exact_dir, mode_dir)
    if ppm.missing_in_left or ppm.missing_in_right:
        failures.append("health: checkpoint sets differ")
    for d in ppm.frames:
        shown = f"{d.differing_pixels} of {d.total_pixels}"
        rows.append((f"pixels differing at {d.frame_name}", "-", shown))

    lateness = mode_sum.get("lateness_max")
    rows.append(("lateness_max", exact_sum.get("lateness_max", "-"), lateness or "-"))
    if (
        lateness is not None
        and mode_sum.get("timing") == "transfer"
        and int(lateness) > LATENESS_LIMIT
    ):
        failures.append(f"lateness: lateness_max {lateness} above {LATENESS_LIMIT}")
    if "irq_lost" in mode_sum:
        rows.append(("irq_lost", "-", mode_sum["irq_lost"]))
    faulted = (exact_sum.get("faulted", "?"), mode_sum.get("faulted", "?"))
    rows.append(("faulted", *faulted))
    for name, summary in (("exact", exact_sum), ("mode", mode_sum)):
        if summary.get("faulted") != "0":
            failures.append(f"health: {name} run faulted")

    lines = [
        f"| Row | exact | {mode_sum.get('timing', 'mode')} |",
        "| --- | --- | --- |",
        *(f"| {a} | {b} | {c} |" for a, b, c in rows),
        "",
    ]
    if failures:
        lines.extend(f"FAIL {f}" for f in failures)
    else:
        lines.append("All limits pass.")
    return "\n".join(lines), failures


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exact", type=Path, required=True, help="exact run dir")
    parser.add_argument("--mode", type=Path, required=True, help="relaxed run dir")
    parser.add_argument(
        "--windows",
        default=",".join(str(w) for w in DEFAULT_WINDOWS),
        help="comma-separated window end frames",
    )
    parser.add_argument(
        "--reference-stats",
        type=Path,
        help="timing.stats whose total sets the reference rate (default: exact's)",
    )
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    ends = [int(w) for w in args.windows.split(",")]
    text, failures = build_report(args.exact, args.mode, ends, args.reference_stats)
    print(text)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
