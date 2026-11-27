"""Find individual DAC sample plays of the host model in Saturn captures.

Usage: uv run --offline --no-project --with numpy python dac_find.py DAC_LOG WAV [WAV ...]

For each request byte, the first plays (up to PER_REQ) that last 150 ms or
more are rendered from the --dac-log as sample-and-hold at the capture's
rate, 150 ms each, and searched for across the whole capture by normalized
cross-correlation (FFT). Both signals are high-passed at 200 Hz first. A
waveform that is in the capture gives a peak near 1 less the music's share;
one that is absent gives the level of chance alignment (about 0.1 or less).
Prints, per request, the median peak per capture, and the capture time of
each peak, so the peaks' spacing can be checked against the render's.
"""

from __future__ import annotations

import sys
import wave
from collections import defaultdict

import numpy as np

MCLK_HZ = 53693175
FRAME_MCLK = 3420 * 262
TPL_S = 0.150
PER_REQ = 3


def load(path: str) -> tuple[np.ndarray, int]:
    with wave.open(path) as w:
        rate = w.getframerate()
        data = np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").astype(np.float64)
        ch = w.getnchannels()
    return data.reshape(-1, ch).sum(axis=1), rate


def highpass(x: np.ndarray, rate: int, hz: float = 200.0) -> np.ndarray:
    spec = np.fft.rfft(x)
    f = np.fft.rfftfreq(len(x), 1.0 / rate)
    spec[f < hz] = 0
    return np.fft.irfft(spec, len(x))


def plays(log: str) -> list[tuple[str, int, list[tuple[int, int]]]]:
    out = []
    cur = None
    for line in open(log):
        p = line.split()
        mclk = (int(p[0]) - 1) * FRAME_MCLK + int(p[1])
        v = int(p[2], 16)
        if len(p) == 4:
            cur = (p[3], mclk, [])
            out.append(cur)
        cur[2].append((mclk, v))
    return out


def render(writes: list[tuple[int, int]], rate: int) -> np.ndarray:
    t0 = writes[0][0]
    n = int(TPL_S * rate)
    times = np.array([(m - t0) / MCLK_HZ * rate for m, _ in writes])
    vals = np.array([v - 0x80 for _, v in writes], dtype=np.float64)
    idx = np.searchsorted(times, np.arange(n), side="right") - 1
    return vals[np.clip(idx, 0, None)]


def main() -> int:
    log, wavs = sys.argv[1], sys.argv[2:]
    by_req = defaultdict(list)
    for req, mclk, w in plays(log):
        dur = (w[-1][0] - w[0][0]) / MCLK_HZ
        if dur >= TPL_S and len(by_req[req]) < PER_REQ:
            by_req[req].append((mclk, w))
    caps = {}
    for path in wavs:
        x, rate = load(path)
        caps[path] = (highpass(x, rate), rate)
    counts = defaultdict(int)
    for req, mclk, w in plays(log):
        if mclk < 9000 * FRAME_MCLK:
            counts[req] += 1
    for req in sorted(by_req):
        line = [f"${req} ({counts[req]} plays)"]
        for path, (x, rate) in caps.items():
            peaks = []
            for mclk, w in by_req[req]:
                t = highpass(render(w, rate), rate)
                t -= t.mean()
                m = len(t)
                nfft = 1 << int(np.ceil(np.log2(len(x) + m)))
                corr = np.fft.irfft(np.fft.rfft(x, nfft) * np.conj(np.fft.rfft(t, nfft)), nfft)
                corr = corr[: len(x) - m]
                c2 = np.concatenate(([0.0], np.cumsum(x * x)))
                energy = np.sqrt(c2[m:] - c2[:-m])[: len(corr)]
                ncc = corr / (energy * np.linalg.norm(t) + 1e-9)
                # Ignore near-silence, where the normalization blows up.
                floor = 0.05 * np.sqrt(np.mean(x * x)) * np.sqrt(m)
                ncc[energy < floor] = 0.0
                k = int(np.argmax(ncc))
                # Distinct hits: maxima over 0.35, 100 ms apart.
                hits = 0
                c = ncc.copy()
                while True:
                    j = int(np.argmax(c))
                    if c[j] < 0.35:
                        break
                    hits += 1
                    c[max(0, j - rate // 10): j + rate // 10] = 0.0
                peaks.append((float(ncc[k]), k / rate, hits))
                break  # every play of a request has the same waveform
            best, at, hits = peaks[0]
            line.append(f"{path.split('/')[-2][:10]}: best {best:.2f} at {at:6.2f}s, hits>0.35 {hits:3d}")
        print("  ".join(line))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
