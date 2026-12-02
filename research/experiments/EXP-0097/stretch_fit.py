"""EXP-0097: does stretching one picture line the two up?
For a host frame and a Saturn capture, search x' = a*x + b and y' = c*y + d
(host to Saturn pixel, nearest) for the fewest mismatched pixels.
Usage: stretch_fit.py HOST.ppm SATURN.ppm"""
import sys
from pathlib import Path
sys.path.insert(0, ".")
from tools.saturn.ppm_tools import read_ppm
from tools.saturn.picture_compare import _HOST_TO_5

hw, hh, h = read_ppm(Path(sys.argv[1]))
sw, sh, s = read_ppm(Path(sys.argv[2]))
H = [[tuple(_HOST_TO_5[h[3 * (y * hw + x) + c]] for c in range(3)) for x in range(hw)] for y in range(hh)]
S = [[tuple(s[3 * (y * sw + x) + c] >> 3 for c in range(3)) for x in range(sw)] for y in range(sh)]

def cost(a, b, c, d, xs, ys):
    bad = 0
    for y in ys:
        sy = int(c * y + d + 0.5)
        if not 0 <= sy < sh:
            bad += len(xs); continue
        row, srow = H[y], S[sy]
        for x in xs:
            sx = int(a * x + b + 0.5)
            bad += not (0 <= sx < sw) or row[x] != srow[sx]
    return bad

xs, ys = range(0, hw, 3), range(0, hh, 3)
n = len(xs) * len(ys)
base = cost(1, 0, 1, 8, xs, ys)
# horizontal stretch with the vertical as assumed, then vertical with the best horizontal
best_h = min(((cost(a / 1000, b, 1, 8, xs, ys), a / 1000, b) for a in range(900, 1101, 5) for b in range(-24, 25)))
best_v = min(((cost(best_h[1], best_h[2], c / 1000, d, xs, ys), c / 1000, d) for c in range(900, 1101, 5) for d in range(-4, 21)))
# refine both around the best
a0, b0, c0, d0 = best_h[1], best_h[2], best_v[1], best_v[2]
ref = min(((cost(a0 + da / 1000, b0 + db, c0 + dc / 1000, d0 + dd, xs, ys), a0 + da / 1000, b0 + db, c0 + dc / 1000, d0 + dd)
           for da in range(-6, 7, 2) for db in (-1, 0, 1) for dc in range(-6, 7, 2) for dd in (-1, 0, 1)))
print(f"as captured (a=1, b=0, c=1, d=8): {base}/{n} = {100*base/n:.1f}% mismatched")
print(f"best horizontal: a={best_h[1]:.3f} b={best_h[2]} -> {100*best_h[0]/n:.1f}%")
print(f"best both: a={ref[1]:.3f} b={ref[2]} c={ref[3]:.3f} d={ref[4]} -> {100*ref[0]/n:.1f}%")
