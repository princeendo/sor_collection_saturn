"""EXP-0089: replay a route's frame records through the DAC ring's pacing (ym_scsp.c dac_pace).

Time: step-ahead pacing (pace_replay.ahead): frame i's step ends at t_i, when
its sound is flushed; the ring plays 735.75 samples a refresh (3,507 ticks)
and each guest frame fills 736. Counts forward jumps, underruns (lead below
zero), back jumps, and the samples the forward jumps and nudges hold.

    python research/experiments/EXP-0089/dac_model.py FRAMES.csv
"""
import sys
sys.path.insert(0, ".")
from pathlib import Path
from tools.saturn.pace_replay import REFRESH_TICKS, load

PER_TICK = 735.75 / REFRESH_TICKS
PER_FRAME = 736.0

def flush_times(step, conv):
    t = 0.0; last_vb = 0; out = []
    for s, c in zip(step, conv):
        t += s
        out.append(t)
        t = max(t, last_vb * REFRESH_TICKS)
        t += c
        last_vb = max(int(t // REFRESH_TICKS) + 1, last_vb + 1)
    return out

def run(times, lead=1800, min_lead=400, resume=900, max_lead=3300, nudge_max=8, avg_n=16, gain=16, start=1000):
    filled = times[start] * PER_TICK + lead
    avg = lead * avg_n
    fwd = under = back = 0; held = 0.0; nudged = 0.0
    for t in times[start + 1:]:
        filled += PER_FRAME
        play = t * PER_TICK
        ld = filled - play
        if ld < min_lead:
            fwd += 1; under += ld < 0
            held += resume - ld; filled += resume - ld; avg = resume * avg_n
        elif ld > max_lead:
            back += 1; filled += lead - ld; avg = lead * avg_n
        else:
            avg += ld - avg / avg_n
            n = int((lead - avg / avg_n) / gain)
            n = max(-nudge_max, min(nudge_max, n))
            filled += n
            if n > 0: nudged += n
    return fwd, under, back, held, nudged

if __name__ == "__main__":
    step, conv = load(Path(sys.argv[1]))
    times = flush_times(step, conv)
    print("lead min resume max nudge | fwd under back held(s) nudged(s)")
    for p in [(1800,400,900,3300,8), (1800,400,900,3300,32), (1800,400,900,3300,64),
              (2400,400,1500,3300,8), (2400,400,1500,3300,32), (2400,600,1800,3300,32),
              (2400,600,1800,3300,64), (2600,300,1800,3300,64), (2800,300,2000,3300,64)]:
        f, u, b, h, n = run(times, *p)
        print(p, "|", f, u, b, f"{h/44100:.1f}", f"{n/44100:.1f}")
