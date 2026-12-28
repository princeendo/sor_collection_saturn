"""M4.1g-songs: how the emulator's slot interpolates, and faults planted in a recording.

    PYTHONPATH=. python research/m4.1g-probes/slot.py CAPTURE.wav STREAM.ADP

The song must not loop. Fits 3,000 samples of the right channel, 2 s into the first
play, with the position between two stream samples cut to 4 to 8 bits (0: exact), then
judges the first play as it is and with faults put in at 5, 9 and 13 s (S3_1C).
"""

import math
import sys
from array import array
from pathlib import Path

from tools.pack import adp
from tools.saturn import audio_gate as gate

wav, stream = map(Path, sys.argv[1:])
left, right = gate.read_wav(wav)
blob = stream.read_bytes()
play = gate.check(wav, stream, [0])["plays"][0]
ref = adp.playback(blob, 0)[1]
n0 = play["start"] + 2 * gate.RATE
p0 = round((n0 - play["right_tau"]) * gate.SLOT_UNITS)
for bits in (0, 4, 5, 6, 7, 8):
    unit = 2048 >> bits if bits else 1
    best = 0.0
    for p in range(p0 - 80, p0 + 81):
        x = []
        for i in range(600):
            k, frac = divmod(p + i * gate.SLOT_UNITS, 2048)
            x.append(ref[k] + (ref[k + 1] - ref[k]) * (frac // unit * unit) / 2048)
        y = right[n0 : n0 + 600]
        g = sum(a * b for a, b in zip(x, y, strict=True)) / sum(a * a for a in x)
        err = sum((b - g * a) ** 2 for a, b in zip(x, y, strict=True))
        best = min(best, 10 * math.log10(err / sum(b * b for b in y)))
    print(f"position to {bits} bits: residual {best:.1f} dB")

faults = [("as recorded", 0, 0.0, "LR"), ("20 samples +3000", 0, 9.0, "LR")]
for n, t, which in (
    (1, 5.0, "LR"),
    (1, 9.0, "LR"),
    (1, 13.0, "LR"),
    (-1, 9.0, "LR"),
    (1, 9.0, "L"),
    (1, 9.0, "R"),
    (2, 9.0, "LR"),
    (4, 13.0, "LR"),
):
    faults.append((f"{abs(n)} {'lost' if n > 0 else 'repeated'}", n, t, which))
for name, n, t, which in faults:
    caps = [array("h", c) for c in (left, right)]
    at = play["start"] + round(t * gate.RATE)
    for c in (c for c, side in zip(caps, "LR", strict=True) if side in which):
        if n > 0:
            del c[at : at + n]
        elif n < 0:
            c.insert(at, c[at])
        elif t:
            for i in range(at, at + 20):
                c[i] = max(-32768, min(32767, c[i] + 3000))
    res = gate.check_play(caps[0], caps[1], blob, play["start"], 0)
    print(
        f"{name}, {t:.0f} s, {which}: "
        f"{'pass' if gate.plays_match([res], 1) else 'FAIL'}, residual "
        f"{res['left_resid_db']:.1f} and {res['right_resid_db']:.1f} dB, "
        f"{len(res['events'])} events, {len(res['slips'])} blocks off the time of "
        f"{res['left_blocks']} and {res['right_blocks']}"
    )
