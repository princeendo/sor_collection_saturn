"""Extra power over the control while each modelled DAC play sounds.

Usage: excess.py DAC_LOG REF_CAPTURE CONTROL CAPTURE [CAPTURE ...]
REF_CAPTURE is the first fixed capture, whose guest-to-capture mapping
(probe.cap_t) was validated on $95/$A5 at -11 ms. Each other capture is
aligned to it around every play by its 10 ms band envelope (+-1 s), using
the music they share. Prints per request the median of
(P_capture - P_control) / P_control over the play's active 10 ms windows.
"""
import sys
import numpy as np
import dac_find
from dac_find import load, plays, MCLK_HZ
from probe3 import band
from probe import cap_t
log, ref_path, ctl_path, *caps = sys.argv[1:]
P = plays(log)
ref, rate = load(ref_path)
W = rate // 100
def env(x):
    b = band(x, 100.0, 4000.0)
    n = len(b) // W
    return (b[: n * W].reshape(n, W) ** 2).mean(axis=1)
E_ref = env(ref)
sigs = {p: env(load(p)[0]) for p in [ctl_path] + caps}
def local_shift(E, i):
    a = np.log10(E_ref[i - 150: i + 150] + 1)
    best = max(range(-100, 101), key=lambda d: np.corrcoef(a, np.log10(E[i - 150 + d: i + 150 + d] + 1))[0, 1])
    return best
dac_find.TPL_S = 0.5
for want in ('8A', '8B', '8C', '8D', '81', '82', '83', '94', '95', 'A5'):
    rows = {p: [] for p in caps}
    for req, mclk, w in P:
        if req != want: continue
        g = mclk / MCLK_HZ
        if g < 20 or g > 125: continue
        i = int((cap_t(g) - 0.011) * 100)
        model = dac_find.render(w, rate)
        m_env = (band(model, 100.0, 4000.0)[: (len(model) // W) * W].reshape(-1, W) ** 2).mean(axis=1)
        active = np.where(m_env > 0.05 * m_env.max())[0]
        if len(active) < 5: continue
        dc = local_shift(sigs[ctl_path], i)
        for p in caps:
            d = local_shift(sigs[p], i)
            pc = sigs[p][i + d + active]
            pk = sigs[ctl_path][i + dc + active]
            rows[p].append(float(np.median((pc - pk) / (pk + 1))))
    print(f"${want}: " + "  ".join(f"{p.split('/')[-2][:12]} {np.median(v):+.2f} (n={len(v)})" for p, v in rows.items()))
