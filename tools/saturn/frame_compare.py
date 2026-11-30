"""Compare BENCH_FRAMES=1 route runs over fixed frame ranges (EXP-0081).

For each state and each range: frames, refreshes used, refreshes lost in
slow frames (VBlanks beyond one), mean 68000 step and conversion ticks
(conversion over shown frames), and the 95th and 99th percentile whole-frame
ticks. The whole route comes first.

    python -m tools.saturn.frame_compare STATE... --ranges 103081-105862,152348-153248
"""

from __future__ import annotations

import argparse
import sys
from collections.abc import Sequence
from pathlib import Path

from tools.saturn.frame_records import SKIPPED, Frame, records_from_state


def _pct(values: list[int], p: float) -> int:
    values = sorted(values)
    return values[min(len(values) - 1, int(p * len(values)))] if values else 0


def range_row(frames: Sequence[Frame], first: int, last: int) -> dict[str, float]:
    part = frames[first - 1 : last]
    shown = [f for f in part if f.conv != SKIPPED]
    return {
        "frames": len(part),
        "refreshes": sum(f.vblanks for f in part),
        "lost": sum(f.vblanks - 1 for f in part if f.vblanks > 1),
        "step": sum(f.step for f in part) / len(part),
        "conv": sum(f.conv for f in shown) / max(len(shown), 1),
        "skipped": len(part) - len(shown),
        "p95": _pct([f.total for f in part], 0.95),
        "p99": _pct([f.total for f in part], 0.99),
    }


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    parser.add_argument("states", type=Path, nargs="+")
    parser.add_argument("--ranges", default="")
    parser.add_argument("--labels", default="", help="comma-separated, one per state")
    parser.add_argument("--skip-all", action="store_true", help="only the given ranges")
    args = parser.parse_args(argv)
    labels = (
        args.labels.split(",")
        if args.labels
        else [p.parent.parent.name for p in args.states]
    )
    out = [
        "run            range              frames refreshes  lost"
        "    step   conv skip   p95   p99"
    ]
    for label, path in zip(labels, args.states, strict=True):
        digest, frames = records_from_state(path, partial=True)
        ranges: list[tuple[int, int]] = [] if args.skip_all else [(1, len(frames))]
        for part in filter(None, args.ranges.split(",")):
            a, b = part.split("-")
            ranges.append((int(a), int(b)))
        for first, last in ranges:
            r = range_row(frames, first, last)
            out.append(
                f"{label:14} {first:7}-{last:<7} {r['frames']:9.0f}"
                f" {r['refreshes']:9.0f} {r['lost']:5.0f} {r['step']:7.1f}"
                f" {r['conv']:6.1f} {r['skipped']:4.0f} {r['p95']:5.0f} {r['p99']:5.0f}"
            )
        out.append(f"{label:14} digest {digest:08X}")
    sys.stdout.write("\n".join(out) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
