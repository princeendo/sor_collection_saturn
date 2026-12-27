# ruff: noqa: B905
import random
import sys

from lab import Lab

g = sys.argv[1]
N = int(sys.argv[2])
lf = int(sys.argv[3])
random.seed(5)


def prog(play):
    if not play:
        return ["1:-"] * N
    o = []
    b = "-"
    for i in range(N):
        if i % 8 == 0:
            b = random.choice(
                ["-", "S", "R", "R", "RB", "B", "BC", "A", "L", "D", "U", "R", "RC"]
            )
        o.append("1:" + b)
    return o


for play in (0, 1):
    pr = prog(play)
    res = []
    for ack in (0, 1):
        L = Lab(g, lagfree=lf)
        z = L.l.lab_z()
        fr = []
        sts = []
        for p in pr:
            if not L.run(p):
                break
            if ack:
                z[4] = 0
            L.l.lab_finish()
            w = L.w
            fr.append(w)
            sts.append(L.h(0xFB00))
        res.append((fr, sts, L.l.lab_stat(2), L.l.lab_stat(3), L.l.lab_stat(0)))
    A, B = res[0][0], res[1][0]
    bad = []
    beyond = 0  # frames that differ outside the sound queue as well
    for i, (x, y) in enumerate(zip(A, B)):
        if x != y:
            d = [
                a
                for a in range(65536)
                if x[a] != y[a] and not (0x9F00 <= a < 0xA800 or 0xFE00 <= a < 0xFF00)
            ]
            if d:
                beyond += any(a != 0xF52A and not 0xF790 <= a < 0xF7B0 for a in d)
                bad.append(
                    (i + 1, len(d), [f"{a:04x}:{x[a]:02x}/{y[a]:02x}" for a in d[:6]])
                )
    print(
        g,
        "play" if play else "attract",
        "lagfree" if lf else "exact",
        len(A),
        "frames that differ outside driver/stack:",
        len(bad),
        "of them outside the sound queue:",
        beyond,
        bad[:4],
        bad[-2:],
        "ym/z80w/catch",
        res[0][2:],
        res[1][2:],
        flush=True,
    )
