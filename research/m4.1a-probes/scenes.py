import sys

from lab import sheet

from common import boot

g = sys.argv[1]
L = boot(g)
s = L.save()
ims = []
for f1, k in [(0, k) for k in range(14 if g == "j" else 15)] + [(1, 5)]:
    L.load(s)
    L.poke(0x88EC, 0, k)
    L.poke(0x88F1, f1)
    L.poke(0xFB00, 0, 0x24)
    seq = []
    r = []
    for i in range(3000):
        if not L.run("1:-" if i % 240 > 4 else "1:S"):
            break
        v = (L.h(0xFB00), L.h(0xFB04), L.h(0xFB02), L.h(0x88EC))
        if not r or r[-1][1] != v:
            r.append((i, v))
        if i in (400, 1000):
            ims.append((f"{g} ec{k:x} f1{f1} +{i} m{v[0]:x}", L.img()))
    print(
        g,
        f"ec={k:x} f1={f1}",
        " ".join(f"+{i}:m{v[0]:x},st{v[1]}.{v[2]},ec{v[3]:x}" for i, v in r[:14]),
    )
sheet(ims, f"cut_{g}.png", 8)
