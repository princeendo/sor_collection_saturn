from lab import Lab

for g in "uej":
    for sec in (0, 7):
        L = Lab(g)
        L.run("250:-")
        while L.h(0xFB00) != 0x1A:
            L.run("6:S 114:-")
        L.run("60:-")
        L.poke(0xFB04, 0, 5)
        L.poke(0xFB02, 0, sec)
        L.run("6:S 180:- 6:S 20:-")
        i = 0
        while L.h(0xFB00) != 0xE and i < 40:
            L.run("6:S 54:-")
            i += 1
        L.run("60:-")
        L.poke(0x881A, 4)
        L.poke(0x88F1, 0x55)
        r = []
        for i in range(5000):
            L.poke(0xDF6C, 52)
            L.run("1:-")
            v = (
                L.b(0x881A),
                L.h(0x88E8),
                L.b(0x88F1),
                L.b(0x88E3),
                hex(L.h(0xFB00)),
                L.h(0xFB04),
                L.h(0xFB02),
            )
            if not r or r[-1][1] != v:
                r.append((i, v, L.h(0x88EA)))
        print(g, sec, r[:10], L.h(0x88EA))
