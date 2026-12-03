"""Route load windows from ``run_mdrt --frame-stats`` output (EXP-0038).

The stats file comes from a ``-DMDRT_PROFILE`` host build of
``tools/host_ref/mdrt/run_mdrt.c`` playing the cartridge, so producing one needs the
cartridge; this module only reads the CSV. Non-idle instructions are
``insns - idle_insns``. Frames are 1-based.

Usage: python -m tools.host_ref.mdrt.route_load STATS --window 660 [--from FIRST]
       [--at FIRST ...]
"""

from __future__ import annotations

import argparse
import csv
from collections.abc import Sequence
from pathlib import Path

_BUTTONS = {
    "S": "MD_BTN_START",
    "A": "MD_BTN_A",
    "B": "MD_BTN_B",
    "C": "MD_BTN_C",
    "U": "MD_BTN_UP",
    "D": "MD_BTN_DOWN",
    "L": "MD_BTN_LEFT",
    "R": "MD_BTN_RIGHT",
}


def busiest_window(per_frame: Sequence[int], length: int) -> tuple[int, float]:
    """Return (first frame, mean) of the earliest window with the highest mean."""
    if length <= 0:
        raise ValueError(f"window length must be positive, got {length}")
    if length > len(per_frame):
        raise ValueError(f"window of {length} frames exceeds {len(per_frame)} frames")
    total = sum(per_frame[:length])
    best_total = total
    best_start = 0
    for start in range(1, len(per_frame) - length + 1):
        total += per_frame[start + length - 1] - per_frame[start - 1]
        if total > best_total:
            best_total = total
            best_start = start
    return best_start + 1, best_total / length


def spans_to_c(spans: str) -> str:
    """Convert ``FRAMES:BUTTONS`` spans to ``{ frames, mask },`` C table entries."""
    entries: list[str] = []
    for span in spans.split():
        count, sep, keys = span.partition(":")
        if not sep or not count.isdigit() or int(count) == 0 or not keys:
            raise ValueError(f"invalid span: {span!r}")
        if keys == "-":
            mask = "0"
        else:
            names: list[str] = []
            for key in keys:
                if key not in _BUTTONS:
                    raise ValueError(f"unknown button {key!r} in span {span!r}")
                names.append(_BUTTONS[key])
            mask = " | ".join(names)
        entries.append(f"{{ {int(count)}, {mask} }}")
    return ", ".join(entries) + ","


def non_idle_per_frame(path: Path) -> list[int]:
    """Read a frame-stats CSV and return non-idle instructions per frame."""
    with path.open(newline="", encoding="ascii") as handle:
        rows = list(csv.DictReader(handle))
    for index, row in enumerate(rows, start=1):
        if int(row["frame"]) != index:
            raise ValueError(f"frame {row['frame']} at row {index}")
    return [int(row["insns"]) - int(row["idle_insns"]) for row in rows]


def _window_line(label: str, values: Sequence[int], first: int, length: int) -> str:
    window = values[first - 1 : first - 1 + length]
    if first < 1 or len(window) != length:
        raise ValueError(f"window {first}+{length} is outside {len(values)} frames")
    mean = sum(window) / length
    return (
        f"{label} {length}-frame window: frames {first}-{first + length - 1}, "
        f"mean {mean:.1f}, max {max(window)}"
    )


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Find the busiest window of non-idle instructions in a "
        "run_mdrt --frame-stats CSV (made by a profiled host build that plays "
        "the cartridge)."
    )
    parser.add_argument("stats", type=Path, help="run_mdrt --frame-stats CSV")
    parser.add_argument("--window", type=int, required=True, help="window length")
    parser.add_argument(
        "--from",
        type=int,
        default=1,
        dest="search_from",
        metavar="FIRST",
        help="search only windows starting at or after this frame",
    )
    parser.add_argument(
        "--at",
        type=int,
        action="append",
        default=[],
        metavar="FIRST",
        help="also report the window starting at this frame (repeatable)",
    )
    args = parser.parse_args(argv)
    try:
        values = non_idle_per_frame(args.stats)
        if args.search_from < 1:
            raise ValueError(f"--from must be at least 1, got {args.search_from}")
        offset = args.search_from - 1
        first, _mean = busiest_window(values[offset:], args.window)
        first += offset
        print(_window_line("busiest", values, first, args.window))
        for at in args.at:
            print(_window_line("chosen", values, at, args.window))
        for start in range(1, len(values) - args.window + 2, args.window):
            print(_window_line("block", values, start, args.window))
    except (OSError, ValueError, KeyError) as error:
        parser.error(str(error))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
