"""EXP-0091: one scale for the whole-game route runs: what a player would see.

For each run's frame records (BENCH_FRAMES=1): refreshes that showed no new
frame (repeated) and frames never shown (skipped), split into play and
stalls (the boot, and frames whose step alone is over two refreshes: loads
the original also stalls in). Hitches in play per minute of the route
(174,180 frames at 59.92 Hz).

    python research/experiments/EXP-0091/scoreboard.py LABEL=STATE ...
"""
import csv
import subprocess
import sys

REFRESH = 3507
SKIPPED = 0xFFFF
BOOT = 514  # stage word 0, section 0 at the route's start (EXP-0088)


def records(state):
    out = subprocess.run(["./invenv.sh", "python", "-m", "tools.saturn.frame_records", "csv", state],
                         check=True, capture_output=True, text=True).stdout.splitlines()
    return [(int(r["frame"]), int(r["step"]), int(r["conv"]), int(r["vblanks"]))
            for r in csv.DictReader(out)]


def score(rows):
    minutes = len(rows) / 59.92 / 60
    rep_play = rep_stall = skip_play = skip_stall = 0
    for frame, step, conv, vb in rows:
        stall = frame <= BOOT or step > 2 * REFRESH
        extra = max(0, vb - 1)
        skipped = conv == SKIPPED
        if stall:
            rep_stall += extra
            skip_stall += skipped
        else:
            rep_play += extra
            skip_play += skipped
    return minutes, rep_play, skip_play, rep_stall + skip_stall, (rep_play + skip_play) / minutes


def main(argv):
    print(f"{'run':30s} {'repeated':>9s} {'skipped':>8s} {'stall':>6s} {'hitches/min':>12s}")
    for arg in argv:
        label, state = arg.split("=", 1)
        _, rep, skip, stall, rate = score(records(state))
        print(f"{label:30s} {rep:9d} {skip:8d} {stall:6d} {rate:12.1f}")


if __name__ == "__main__":
    main(sys.argv[1:])
