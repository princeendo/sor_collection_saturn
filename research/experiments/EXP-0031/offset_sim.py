"""Replay EXP-0030's frame timing through its sound pacing (EXP-0031).

Usage: offset_sim.py FRAMES.csv  (from `bench_dump export`)

FM changes reached the SCSP at each frame's flush; DAC samples played on
the ring's own timeline. Prints when each frame's FM sounds relative to the
start of its DAC samples, per route window.
"""

import csv
import sys

with open(sys.argv[1]) as fh:
    rows = list(csv.DictReader(fh))
mode = sys.argv[2] if len(sys.argv) > 2 else "now"
HZ = 59.826
TPR = 3507.09
TICK = 1 / (HZ * TPR)
SR = 44100
FRAME_MCLK = 262 * 3420
SMCLK = 7 * 144
YM = 53267
LEAD, MIN, MAX = 1104, 800, 2400
shift = LEAD
t = 0.0
Y = 0
rem = 0
filled = LEAD
out = []
events = 0
frame_ring = LEAD
for r in rows:
    n = int(r["frame"])
    step = int(r["step"])
    total = int(r["total"])
    start = t
    flush = start + step * TICK
    # frame events start at frame_ring (set at previous flush)
    dac_start = frame_ring / SR
    rem += FRAME_MCLK
    Y += rem // SMCLK
    rem %= SMCLK
    pos = Y * SR // YM + shift
    filled = max(filled, pos)
    play = int(flush * SR) // 128 * 128
    lead = filled - play
    if lead < MIN:
        shift += LEAD - lead
        filled = play + LEAD
        events += 1
    elif lead > MAX:
        shift -= lead - LEAD
        filled = play + LEAD
        events += 1
    frame_ring = Y * SR // YM + shift
    out.append((n, flush - dac_start, step, lead))
    t += total * TICK


def stats(a, b):
    v = [x[1] * 1000 for x in out if a <= x[0] < b]
    v.sort()
    d = [
        (out[i][1] - out[i - 1][1]) * 1000
        for i in range(1, len(out))
        if a <= out[i][0] < b
    ]
    big = sum(1 for x in d if abs(x) > 5)
    print(
        f"frames {a}-{b}: FM-minus-DAC offset ms"
        f" p10 {v[len(v) // 10]:.1f} p50 {v[len(v) // 2]:.1f}"
        f" p90 {v[9 * len(v) // 10]:.1f} min {v[0]:.1f} max {v[-1]:.1f};"
        f" frame-to-frame |change|>5ms: {big}/{len(d)}"
    )


print("pace corrections", events)
for a, b in ((1, 361), (361, 1101), (1101, 1921), (1921, 2581), (660, 2581)):
    stats(a, b)
