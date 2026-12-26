from common import boot

for g in "uej":
    L = boot(g)
    L.run("30:-")
    s = L.save()
    for gv in (0, 16, 48, 80, 111, 112, 192):
        for hp in (52, 3, 1):
            L.load(s)
            L.poke(0xF616, 0, gv)
            L.poke(0xDF6C, hp)
            L.run("4:A 1:-")
            st = L.h(0xDF00)
            L.run("60:-")
            print(
                g,
                "gauge",
                gv,
                "life",
                hp,
                "state",
                hex(st),
                "life after",
                L.b(0xDF6C),
                end=" | ",
            )
        print()
