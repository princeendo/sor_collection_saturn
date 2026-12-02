"""EXP-0092: in-play lost refreshes and mean step + conversion per stage area,
for runs on paths with known stage areas.

    python research/experiments/EXP-0092/areas.py STAGES LABEL=STATE ...
"""
import csv, subprocess, sys

REFRESH, BOOT = 3507, 514


def rows(state):
    out = subprocess.run(["./invenv.sh", "python", "-m", "tools.saturn.frame_records", "csv", state],
                         check=True, capture_output=True, text=True).stdout.splitlines()
    return [(int(r["frame"]), int(r["step"]), int(r["conv"]), int(r["vblanks"])) for r in csv.DictReader(out)]


def main(stages, runs):
    lines = [l.split() for l in open(stages)]
    areas = []
    for i, (f, a, b) in enumerate(lines):
        end = int(lines[i + 1][0]) - 1 if i + 1 < len(lines) else 174180
        areas.append((f"{a}/{b}", int(f), end))
    data = [(label, rows(state)) for label, state in runs]
    print(f"{'area':10s} {'frames':>7s}" + "".join(f" {label[:16]:>22s}" for label, _ in data))
    for key, a, b in areas:
        if b - a < 3000:
            continue
        cells = []
        for _, r in data:
            play = [x for x in r[a - 1:b] if not (x[0] <= BOOT or x[1] > 2 * REFRESH)]
            lost = sum(max(0, x[3] - 1) for x in play)
            mean = sum(x[1] + (x[2] if x[2] != 0xFFFF else 0) for x in play) / max(1, len(play))
            cells.append(f"{mean:7.0f} {lost:5d} {1000 * lost / max(1, len(play)):5.1f}")
        print(f"{key:10s} {b - a + 1:7d}" + "".join(f" {c:>22s}" for c in cells))


if __name__ == "__main__":
    main(sys.argv[1], [a.split("=", 1) for a in sys.argv[2:]])
