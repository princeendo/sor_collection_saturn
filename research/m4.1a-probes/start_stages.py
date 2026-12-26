from lab import Lab, sheet

from common import objs

for g in "uej":
    L = Lab(g)
    L.run("250:-")
    while L.h(0xFB00) != 0x1A:
        L.run("6:S 114:-")
    L.run("60:-")
    s = L.save()
    ims = []
    for st in range(8):
        L.load(s)
        L.poke(
            0xFB04,
            0,
            st,
        )
        L.poke(0xFB02, 0, int(st >= 6))
        L.run("6:S 180:- 6:S 20:-")
        k = 0
        seen = []
        while L.h(0xFB00) != 0xE and k < 40:
            L.run("6:S 54:-")
            k += 1
            if L.h(0xFB00) != (seen[-1] if seen else None):
                seen.append(L.h(0xFB00))
        L.run("100:-")
        ims.append((f"{g} idx{st}.{L.h(0xFB02)} +100", L.img()))
        L.run("6:S 6:- 400:R")
        ims.append((f"{g} +400 {L.h(0xFB04)}.{L.h(0xFB02)}", L.img()))
        print(
            g,
            st,
            [hex(x) for x in seen],
            L.h(0xFB04),
            L.h(0xFB02),
            objs(L).split("\n")[0],
        )
    sheet(ims, f"stg_{g}.png", 8)
