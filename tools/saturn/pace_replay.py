"""Replay a route's per-frame work under frame pacing policies (EXP-0087).

Input: the CSV of `python -m tools.saturn.frame_records csv STATE`
(frame, step, conv, total, vblanks). A frame's work is its step (the 68000
step and sound) plus its conversion. Frames the recorded run did not show
have no conversion time; they get the median of the shown frames within 16
frames of them.

Policies, with one refresh every REFRESH_TICKS FRT/128 ticks and a frame
handed over at time t committed at the first VBlank after t:

- `current`: the port's PORT_PACING=1 (main.c pace_present, EXP-0025/0027):
  wait for the display after a frame in time, hand a late frame over
  without waiting, drop a frame while the VDPs still hold the last one, and
  keep an absolute schedule up to PACE_MAX_DEBT refreshes behind.
- `ahead`: PORT_PACING=2. After a hand-over the next step starts at once;
  its conversion waits until the frame before has been committed.
- `fifo N`: up to N converted frames wait for their VBlanks, committed one
  a VBlank in order; emulation waits only when N are waiting.

For each policy: the refreshes the route takes, those beyond one a frame
(lost), frames shown, refreshes that showed no new frame (repeated) and
frames never shown (skipped).

    python -m tools.saturn.pace_replay FRAMES.csv
"""

from __future__ import annotations

import argparse
import csv
import statistics
import sys
from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path

REFRESH_TICKS = 3507.0
PACE_SLACK_TICKS = 150
PACE_MAX_DEBT = 6
SKIPPED = 0xFFFF


@dataclass(frozen=True)
class Outcome:
    refreshes: int
    lost: int
    shown: int
    repeated: int
    skipped: int


def load(path: Path) -> tuple[list[int], list[int]]:
    """Steps and conversions, skipped frames' conversions filled in."""
    with path.open() as f:
        rows = list(csv.DictReader(f))
    step = [int(r["step"]) for r in rows]
    raw = [int(r["conv"]) for r in rows]
    conv = []
    for i, c in enumerate(raw):
        if c != SKIPPED:
            conv.append(c)
            continue
        near = [x for x in raw[max(0, i - 16) : i + 16] if x != SKIPPED]
        conv.append(int(statistics.median(near)) if near else 0)
    return step, conv


def _vblanks(t: float) -> int:
    """VBlanks passed by time t (VBlank k at k * REFRESH_TICKS, k >= 1)."""
    return int(t // REFRESH_TICKS)


def current(
    step: Sequence[int], conv: Sequence[int]
) -> tuple[float, list[tuple[int, int]]]:
    t = 0.0
    due = 1
    last_conv = 0
    pending = False
    commit_vb = 0
    shows: list[tuple[int, int]] = []
    for i, s in enumerate(step):
        t += s
        count = _vblanks(t)
        if pending and count >= commit_vb:
            pending = False
        since = t - count * REFRESH_TICKS
        behind = count - due
        late = behind >= 0 or (
            behind == -1 and since + last_conv + PACE_SLACK_TICKS > REFRESH_TICKS
        )
        held = pending
        if not late and not held:
            t += conv[i]
            last_conv = conv[i]
            commit_vb = _vblanks(t) + 1
            shows.append((commit_vb, i))
            t = commit_vb * REFRESH_TICKS
            pending = False
            due += 1
            due = max(due, _vblanks(t) + 1 - PACE_MAX_DEBT)
        elif not late:
            t = commit_vb * REFRESH_TICKS
            pending = False
            due = _vblanks(t) + 1
        else:
            due += 1
            due = max(due, count - PACE_MAX_DEBT)
            if not held:
                t += conv[i]
                last_conv = conv[i]
                commit_vb = _vblanks(t) + 1
                pending = True
                shows.append((commit_vb, i))
    return t, shows


def ahead(
    step: Sequence[int], conv: Sequence[int]
) -> tuple[float, list[tuple[int, int]]]:
    t = 0.0
    last_vb = 0
    shows: list[tuple[int, int]] = []
    for i, s in enumerate(step):
        t += s
        t = max(t, last_vb * REFRESH_TICKS)
        t += conv[i]
        last_vb = max(_vblanks(t) + 1, last_vb + 1)
        shows.append((last_vb, i))
    return t, shows


def fifo(
    step: Sequence[int], conv: Sequence[int], depth: int
) -> tuple[float, list[tuple[int, int]]]:
    t = 0.0
    waiting: list[int] = []
    last_vb = 0
    shows: list[tuple[int, int]] = []
    for i, s in enumerate(step):
        waiting = [v for v in waiting if v * REFRESH_TICKS > t]
        if len(waiting) >= depth:
            t = waiting.pop(0) * REFRESH_TICKS
        t += s + conv[i]
        last_vb = max(_vblanks(t) + 1, last_vb + 1)
        waiting.append(last_vb)
        shows.append((last_vb, i))
    return t, shows


def outcome(t: float, shows: Sequence[tuple[int, int]], frames: int) -> Outcome:
    refreshes = _vblanks(t) + 1
    repeated = skipped = 0
    prev_vb, prev_f = 0, -1
    for vb, f in shows:
        repeated += max(0, vb - prev_vb - 1)
        skipped += max(0, f - prev_f - 1)
        prev_vb, prev_f = vb, f
    return Outcome(refreshes, refreshes - frames, len(shows), repeated, skipped)


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("csv", type=Path)
    args = parser.parse_args(argv)
    step, conv = load(args.csv)
    n = len(step)
    runs = [("current", current(step, conv)), ("ahead", ahead(step, conv))]
    runs += [(f"fifo {d}", fifo(step, conv, d)) for d in (1, 2, 3)]
    print(f"{n} frames")
    print("policy     refreshes   lost   shown repeated skipped")
    for name, (t, shows) in runs:
        o = outcome(t, shows, n)
        print(
            f"{name:10s} {o.refreshes:9d} {o.lost:6d} {o.shown:7d}"
            f" {o.repeated:8d} {o.skipped:7d}"
        )
    return 0


if __name__ == "__main__":
    sys.exit(main())
