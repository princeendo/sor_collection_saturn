"""Bass and drum timing against a reference, per 1 s window (EXP-0031).

Usage: band_lag.py REFERENCE.wav CANDIDATE.wav MIN_LAG_MS MAX_LAG_MS

For the low band (< 150 Hz: bass and kick) and the high band (> 2.5 kHz:
snare and hats), finds the lag that best matches the candidate's onset
strength (1 ms log-energy rises) to the reference's in each window. When
FM and DAC share a timeline, both bands have the same lag. A periodic bass
line can lock the low band one beat off.
"""

import math
import sys
import wave
from array import array


def read(path):
    with wave.open(path) as w:
        n = w.getnframes()
        r = w.getframerate()
        a = array("h")
        a.frombytes(w.readframes(n))
    return [(a[2 * i] + a[2 * i + 1]) * 0.5 for i in range(n)], r


def lp(x, r, c):
    a = 1 - math.exp(-2 * math.pi * c / r)
    y1 = y2 = 0.0
    o = [0.0] * len(x)
    for i, v in enumerate(x):
        y1 += a * (v - y1)
        y2 += a * (y1 - y2)
        o[i] = y2
    return o


H = 0.001


def env(x, r):
    h = int(r * H)
    e = [
        10 * math.log10(sum(v * v for v in x[i : i + h]) / h + 1)
        for i in range(0, len(x) - h, h)
    ]
    # onset strength: positive first difference
    return [max(0.0, e[i] - e[i - 3]) for i in range(3, len(e))]


def bands(path):
    x, r = read(path)
    low = lp(x, r, 150)
    m = lp(x, r, 2500)
    return {
        "low": env(low, r),
        "high": env([a - b for a, b in zip(x, m, strict=True)], r),
    }


def best(a, b, start, n, lo, hi):
    best = (-1, 0)
    seg = a[start : start + n]
    for lag in range(lo, hi):
        s = b[start + lag : start + lag + n]
        if len(s) < n:
            break
        c = sum(p * q for p, q in zip(seg, s, strict=True))
        if c > best[0]:
            best = (c, lag)
    return best[1]


ref = bands(sys.argv[1])
sat = bands(sys.argv[2])
lo, hi = int(sys.argv[3]), int(sys.argv[4])
rows = []
for w in range(0, 30):
    st = w * 1000
    low = best(ref["low"], sat["low"], st, 1000, lo, hi)
    h = best(ref["high"], sat["high"], st, 1000, lo, hi)
    rows.append((w, low, h))
    print(f"{w:2d}s low {low:4d} high {h:4d} drum-minus-bass {h - low:+4d} ms")
d = sorted(h - low for _, low, h in rows)
print("diff p10/p50/p90", d[3], d[15], d[26])
