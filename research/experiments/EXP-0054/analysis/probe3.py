import sys
import numpy as np
import dac_find
from dac_find import load, plays, MCLK_HZ
import probe
from probe import ncc_curve, cap_t, P, xf, xc, rate
def band(x, lo=100.0, hi=4000.0):
    spec = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1.0 / rate)
    spec[(f < lo) | (f > hi)] = 0
    return np.fft.irfft(spec, len(x))
bf_, bc_ = band(xf), band(xc)
for tpl in (0.03, 0.15):
    dac_find.TPL_S = tpl
    print(f"band 100 Hz-4 kHz, {int(tpl*1000)} ms templates:")
    for want in ('8A', '8B', '8C', '8D', '81', '82', '83', 'A5', '95'):
        rows = []
        for req, mclk, w in P:
            if req != want: continue
            g = mclk / MCLK_HZ
            if g < 20 or g > 125: continue
            if (w[-1][0] - w[0][0]) / MCLK_HZ < tpl: continue
            t = band(dac_find.render(w, rate)); t -= t.mean()
            at = int((cap_t(g) - 0.011) * rate)
            lo, hi = at - rate // 25, at + rate // 25
            rows.append((float(ncc_curve(bf_[lo: hi + len(t)], t).max()), float(ncc_curve(bc_[lo: hi + len(t)], t).max())))
        if rows:
            a = np.array(rows)
            print(f"  ${want}: {len(rows):3d} plays  fixed median {np.median(a[:,0]):.2f}  control {np.median(a[:,1]):.2f}  fixed>control {np.mean(a[:,0] > a[:,1])*100:.0f}%")
