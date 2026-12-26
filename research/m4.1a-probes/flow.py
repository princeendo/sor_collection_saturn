# ruff: noqa: B007, B023, E501, RUF005
from common import boot


def step(L):
    L.poke(0xFB00, 0, 0x20)
    i = 0
    L.run("1:-")
    while L.h(0xFB00) in (0x20, 0x22) and i < 9:
        L.run("1:-")
        i += 1
    m = L.h(0xFB00)
    v = (L.h(0xFB04), L.h(0xFB02))
    return m, v


def adv(L):
    """as the game does it: section end; a stage end shows mode $2C and comes back to $20/$22"""
    m, v = step(L)
    ec = L.h(0x88EC)
    if m == 0x2C:
        m, v = step(L)
        return v, ec
    while False:
        pass
    return v, None


for g in "uej":
    L = boot(g)
    s = L.save()

    def path(st, sec, **k):
        L.load(s)
        L.poke(0xFB04, 0, st)
        L.poke(0xFB02, 0, sec)
        L.poke(0xFB09, 0)
        L.poke(0x88F1, k.get("f1", 0))
        out = [(st, sec)]
        for i in range(12):
            if "route" in k:
                L.poke(0xFB08, k["route"])
            if "e3" in k:
                L.poke(0x88E3, k["e3"])
            v, ec = adv(L)
            out.append(
                v
                if ec is None
                else (
                    "scene",
                    ec,
                )
                + v
            )
            if ec is not None:
                break
            if k.get("one"):
                break
        return " ".join(".".join(map(str, x)) for x in out)

    print(g)
    for st in (0, 1, 2, 3):
        print("  ", path(st, 0))
    for r in (1, 2, 3, 4):
        print("   route", r, path(4, 0, route=r))
    for e in range(1, 9):
        print("   door", e, path(5, 0, e3=e, one=1), end=" ;")
    print()
    for f in (0, 1):
        print("   f1", f, "e3=9", path(5, 0, e3=9, f1=f))
    print("  ", path(6, 1), "|", path(7, 1))
