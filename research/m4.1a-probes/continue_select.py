# ruff: noqa: B007
from lab import sheet

from common import boot

ims = []
for g in "uej":
    L = boot(g)
    L.run("30:-")
    s = L.save()
    for flags in ((0, 0), (1, 0), (0, 1), (1, 1)):
        L.load(s)
        L.poke(0xFB0C, *flags)
        L.poke(0xDF8A, 0, 0)
        i = 0
        while L.h(0xDF00) < 0x5A and i < 6000:
            L.poke(0xDF6C, 1)
            L.poke(0xDF8A, 0, 0)
            L.run("10:R 10:-")
            i += 20
        while L.h(0xDF00) != 0x5A and i < 900:
            L.run("1:C" if i % 30 < 2 else "1:-")
            i += 1
        r = []
        L.poke(0xFB0C, *flags)
        L.run("20:-")
        for k in range(14):
            L.run("4:R 8:-")
            r.append(L.h(0xDF0C))
            if r[-1] in (0, 2):
                ims.append((f"{g} {flags} ch{r[-1]}", L.img()))
        print(g, flags, L.f, hex(L.h(0xDF00)), "cycle", r)
sheet(ims, "ash.png", 4)
