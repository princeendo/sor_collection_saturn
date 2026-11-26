"""Compare DAC ring pacing rules on a run's frame timing (EXP-0031).

Usage: pacing_sim.py FRAMES.csv  (from `bench_dump export`)

Counts timeline jumps and frames whose data arrived late for a target lead
steered by small per-frame nudges, with forward jumps to a low resume lead.
"""

import csv
import sys

with open(sys.argv[1]) as fh:
    rows = list(csv.DictReader(fh))
HZ = 59.826
TPR = 3507.09
TICK = 1 / (HZ * TPR)
SR = 44100
FRAME_MCLK = 262 * 3420
SMCLK = 7 * 144
YM = 53267


def run(target, lo, hi, gain=16, maxn=8, verbose=False, to_lo=None):
    shift = target
    t = 0.0
    Y = 0
    rem = 0
    filled = target
    avg = target * 16
    jumps = []
    late = []
    tot = 0
    for r in rows:
        n = int(r["frame"])
        step = int(r["step"])
        total = int(r["total"])
        flush = t + step * TICK
        rem += FRAME_MCLK
        Y += rem // SMCLK
        rem %= SMCLK
        pos = Y * SR // YM + shift
        filled = max(filled, pos)
        play = int(flush * SR) // 32 * 32
        lead = filled - play
        if lead < 735:
            late.append(n)
        if lead < lo or lead > hi:
            goal = target if (to_lo is None or lead > hi) else to_lo
            jumps.append((n, round((goal - lead) / 44.1)))
            shift += goal - lead
            filled = play + goal
            avg = goal * 16
        elif gain is not None:
            avg += lead - avg // 16
            e = (target - avg // 16) // gain
            e = max(-maxn, min(maxn, e))
            shift += e
            if e < 0:
                filled += e
            tot += abs(e)
        t += total * TICK
    print(
        f"target {target} [{lo},{hi}] gain {gain} max {maxn}: jumps {jumps}"
        f" late {len(late)} {late[:30]} |nudge| total {tot}"
    )


# EXP-0030's rule: jumps only, to a 1,104-sample lead.
run(1104, 800, 2400, gain=None)
run(1800, 400, 3300)
run(1800, 400, 3300, to_lo=900)
run(1800, 600, 3300, to_lo=1000)
run(1800, 735, 3300, to_lo=1000)
run(2000, 600, 3300, to_lo=1000)
