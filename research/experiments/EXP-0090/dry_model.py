"""EXP-0090: how often the DAC ring runs past its fill point between flushes.

The SH-2's underrun counter (ym_scsp.c dac_pace) tests the lead after the
frame's release, so it misses a ring that ran dry before the release came.
This replays the recorded frames (EXP-0089 dac_model.py timing, with
EXP-0089's pacing: resume 1,800, nudge 32) and counts, before each flush,
how far the playback got past the samples filled so far.

    python research/experiments/EXP-0090/dry_model.py FRAMES.csv
"""
import sys
sys.path.insert(0, "research/experiments/EXP-0089")
sys.path.insert(0, ".")
from pathlib import Path
import dac_model as m
from tools.saturn.pace_replay import load

def main(path):
    step, conv = load(Path(path))
    times = m.flush_times(step, conv)
    lead, mn, rs, mx, nd = 1800, 400, 1800, 3300, 32
    filled = times[1000] * m.PER_TICK + lead
    avg = lead * 16
    dips = {128: 0, 64: 0, 0: 0}
    past = 0.0
    for t in times[1001:]:
        play = t * m.PER_TICK
        low = filled - play
        for k in dips:
            dips[k] += low < k
        past += max(0.0, -low)
        filled += m.PER_FRAME
        ld = filled - play
        if ld < mn:
            filled += rs - ld; avg = rs * 16
        elif ld > mx:
            filled += lead - ld; avg = lead * 16
        else:
            avg += ld - avg / 16
            n = max(-nd, min(nd, int((lead - avg / 16) / 16)))
            filled += n
    print("frames whose ring ran below 128 / 64 / 0 samples ahead:", dips[128], dips[64], dips[0])
    print(f"samples played past the fill point: {int(past)} ({past / 44100:.1f} s)")

if __name__ == "__main__":
    main(sys.argv[1])
