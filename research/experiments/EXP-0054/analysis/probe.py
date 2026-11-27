import sys
import numpy as np
from dac_find import load, highpass, plays, render, MCLK_HZ, FRAME_MCLK
log, fixed, control = sys.argv[1:4]
P = plays(log)
xf, rate = load(fixed); xc, _ = load(control)
hf, hc = highpass(xf, rate), highpass(xc, rate)
def ncc_curve(x, t):
    m = len(t); nfft = 1 << int(np.ceil(np.log2(len(x) + m)))
    corr = np.fft.irfft(np.fft.rfft(x, nfft) * np.conj(np.fft.rfft(t, nfft)), nfft)[: len(x) - m]
    c2 = np.concatenate(([0.0], np.cumsum(x * x))); e = np.sqrt(c2[m:] - c2[:-m])[: len(corr)]
    return corr / (e * np.linalg.norm(t) + 1e-9)
def cap_t(g):
    return 63.85 + (g - 38.84) * (18.05 / 18.02)

if __name__ == "__main__":
    # Anchor: $95 plays, matched in the fixed capture.
    anchors = []
    for req, mclk, w in P:
        if req == '95':
            t = highpass(render(w, rate), rate); t -= t.mean()
            c = ncc_curve(hf, t)
            # nearest strong peak to a linear guess is found later; collect all peaks > 0.5
            idx = np.where(c > 0.5)[0]
            anchors.append((mclk / MCLK_HZ, idx / rate if len(idx) else None))
    print("anchors ($95 guest s -> capture s with r>0.5):")
    for g, ts in anchors:
        print(f"  g{g:.2f}: {np.unique(np.round(ts, 2)) if ts is not None else None}")
    print("per play near its predicted time (+-40 ms): best NCC fixed / control; fixed-control RMS ratio over 150 ms")
    for req, mclk, w in P:
        if req not in ('8A', '8B', '8C', '8D', '81', '82', 'A5', '94', '95'):
            continue
        g = mclk / MCLK_HZ
        if g < 20 or g > 140:
            continue
        t = highpass(render(w, rate), rate); t -= t.mean()
        m = len(t)
        at = int(cap_t(g) * rate)
        lo, hi = at - rate // 25, at + rate // 25
        def best(x):
            seg = x[lo: hi + m]
            c = ncc_curve(seg, t)
            return float(c.max()), (int(np.argmax(c)) + lo - at) / rate * 1000
        bf, df = best(hf); bc, dc = best(hc)
        win = slice(at, at + m)
        ratio = np.sqrt(np.mean(xf[win] ** 2) / (np.mean(xc[win] ** 2) + 1e-9))
        dur = (w[-1][0] - w[0][0]) / MCLK_HZ * 1000
        print(f"  ${req} g{g:7.2f} dur {dur:5.0f} ms: fixed {bf:.2f} ({df:+.0f} ms)  control {bc:.2f}  loudness x{ratio:.2f}")
