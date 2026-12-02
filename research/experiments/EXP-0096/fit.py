"""EXP-0096: Saturn step time per frame against host per-frame counts (sway fight)."""
import csv, sys

def mean(v): return sum(v) / len(v)
def corr(a, b):
    ma, mb = mean(a), mean(b)
    num = sum((x - ma) * (z - mb) for x, z in zip(a, b))
    da = sum((x - ma) ** 2 for x in a) ** 0.5; db = sum((z - mb) ** 2 for z in b) ** 0.5
    return num / (da * db) if da and db else 0.0
def lstsq(rows, y):
    n = len(rows[0])
    M = [[sum(r[i] * r[j] for r in rows) for j in range(n)] + [sum(r[i] * t for r, t in zip(rows, y))] for i in range(n)]
    for i in range(n):
        piv = max(range(i, n), key=lambda k: abs(M[k][i])); M[i], M[piv] = M[piv], M[i]
        if abs(M[i][i]) < 1e-12: continue
        for k in range(n):
            if k != i:
                f = M[k][i] / M[i][i]
                M[k] = [a - f * b for a, b in zip(M[k], M[i])]
    return [M[i][n] / M[i][i] if abs(M[i][i]) > 1e-12 else 0.0 for i in range(n)]
sat = list(csv.DictReader(open(sys.argv[1])))     # frame_records csv
host = list(csv.DictReader(open(sys.argv[2])))    # run_mdrt --frame-stats
lo, hi = int(sys.argv[3]), int(sys.argv[4])
cols = ["cycles", "aot_insns", "step_insns", "irqs", "vdp_data", "vdp_ctrl", "dma_bytes",
        "native_calls", "call_interp_insns", "call_aot_insns"]
# host row i is frame i+1; saturn frame f's step runs guest frame f
H = {int(r["frame"]): r for r in host}
X, y, conv, frames = [], [], [], []
for r in sat[lo - 1:hi - 1]:
    f = int(r["frame"])
    h = H.get(f)
    if h is None: continue
    X.append([float(h[c]) for c in cols]); y.append(float(r["step"])); conv.append(float(r["conv"])); frames.append(f)
cols_v = list(zip(*X))
print("frames", len(y), "mean step", round(mean(y)), "mean conv", round(mean(conv)))
for c, col in zip(cols, cols_v):
    print(f"{c:18s} mean {mean(col):10.1f}  corr with step {corr(col, y):+.2f}")
# scale columns for conditioning
sc = [max(abs(v) for v in col) or 1.0 for col in cols_v]
rows = [[v / k for v, k in zip(r, sc)] + [1.0] for r in X]
coef = lstsq(rows, y)
coef = [k / s_ for k, s_ in zip(coef[:-1], sc)] + [coef[-1]]
pred = [sum(k * v for k, v in zip(coef, r + [1.0])) for r in X]
my = mean(y)
print("fit R^2", round(1 - sum((a - b) ** 2 for a, b in zip(y, pred)) / sum((a - my) ** 2 for a in y), 3))
for c, k, col in zip(cols + ["const"], coef, cols_v + [[1.0]]):
    print(f"{c:18s} {k:10.4f} ticks each, {k * mean(col):8.0f} ticks a frame on average")
sp = [t > 4500 for t in y]
print("spikes", sum(sp))
for c, col in zip(cols, cols_v):
    a = [v for v, s_ in zip(col, sp) if not s_]; b = [v for v, s_ in zip(col, sp) if s_]
    print(f"{c:18s} normal {mean(a):10.1f}  spike {mean(b):10.1f}")
