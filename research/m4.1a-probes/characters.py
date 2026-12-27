# ruff: noqa: B007
from lab import Lab, sheet

for g in "uej":
    for n in (1200,):
        L = Lab(g)
        i = 0
        while L.h(0xFB00) != 0x0A and i < 3000:
            L.run("1:-")
            i += 1
        L.run("60:-")
        print(g, L.f, hex(L.h(0xFB00)), end=" ")
        L.run("20:UB 6:UBS 120:-")
        print("ef", L.b(0x88EF), hex(L.h(0xFB00)))
        ims = [("menu", L.img())]
        # 1 player -> select: step through characters, both directions; HUD name in play
        L.run("6:S 200:-")
        s = L.save()
        for k in range(6):
            L.load(s)
            for _ in range(k):
                L.run("4:R 26:-")
            ims.append((f"{g} sel R{k} m{L.h(0xFB00):x}", L.img()))
            L.run("6:S 20:-")
            i = 0
            while L.h(0xFB00) != 0xE and i < 60:
                L.run("6:S 54:-")
                i += 1
            L.run("90:-")
            ims.append(
                (f"{g} R{k} ch{L.h(0xDF0C):x} life{L.b(0xDF6C)}/{L.b(0xDF6D)}", L.img())
            )
            print(
                g,
                k,
                "char",
                hex(L.h(0xDF0C)),
                "full",
                L.b(0xDF6D),
                "ff18",
                L.h(0xFF18),
                L.sh(0xFF1A),
            )
        sheet(ims, f"chr_{g}.png", 7)
