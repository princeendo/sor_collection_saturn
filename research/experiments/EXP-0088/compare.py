"""EXP-0088: compare air runs' frame records against the EXP-0087 step-ahead run."""
import csv, subprocess, sys, glob
R = 3507
def load(state):
    out = subprocess.run(["./invenv.sh", "python", "-m", "tools.saturn.frame_records", "csv", state],
                         check=True, capture_output=True, text=True).stdout.splitlines()
    rows = list(csv.DictReader(out))
    return [int(r["step"]) for r in rows], [int(r["conv"]) for r in rows], [int(r["vblanks"]) for r in rows]
runs = [("base", glob.glob("local/slave-sh2/raw/ah-air.*/mcs/*.mca")[0])]
for lab in sys.argv[1:]:
    g = glob.glob(f"local/exp88/raw/{lab}.*/mcs/*.mca")
    if g: runs.append((lab, g[0]))
data = {k: load(v) for k, v in runs}
spans = [(0, 2000), (54000, 56000), (102000, 106000), (110000, 112000), (132000, 134000), (0, 174180)]
print("%-16s" % "frames", *["%28s" % k for k, _ in runs])
for a, b in spans:
    cells = []
    for k, _ in runs:
        s, c, v = data[k]
        st = sum(s[a:b]) / (b - a)
        lost = sum(x - 1 for x in v[a:b] if x > 1)
        cells.append("step %6.0f lost %5d" % (st, lost))
    print("%-16s" % f"{a}-{b}", *["%28s" % x for x in cells])
for k, _ in runs:
    s, c, v = data[k]
    print(k, "frames", len(s), "refreshes", sum(v))
