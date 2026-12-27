# ruff: noqa: E501
from common import boot

for g in "uej":
    L = boot(g)
    s = L.save()
    for st, sec in ((0, 0), (0, 1), (0, 2), (1, 0)):
        r = []
        for b in ("-", "A", "B", "C"):
            L.load(s)
            L.poke(0xFB02, 0, sec, 0, st)
            L.poke(0xFB12, 1)
            L.poke(0xDF00, 0, 0x4A)
            L.run("10:" + b)
            a = L.b(0xFB12)
            L.poke(0xFB02, 0, sec, 0, st)
            L.poke(0xFB09, 0x80 if sec == 2 else 0)
            L.poke(0xFB00, 0, 0x20)
            L.poke(0xFB12, a)
            i = 0
            while L.h(0xFB00) != 0xE and i < 400:
                L.run("1:-")
                i += 1
            r.append(
                (
                    b,
                    a,
                    f"next {L.h(0xFB04)}.{L.h(0xFB02)} ash{L.b(0xFB0C)} shiva{L.b(0xFB0D)}",
                )
            )
        print(g, f"{st}.{sec}", r)
