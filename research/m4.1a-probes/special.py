"""What the special costs, by gauge, life and character; then player 2's own gauge."""

from common import boot

for g in "uej":
    L = boot(g)
    L.run("30:-")
    s = L.save()
    for gv in (0, 16, 48, 80, 111, 112, 192):
        for hp in (52, 3, 1):
            seen = {}
            for kind in range(0, 14, 2):
                L.load(s)
                L.poke(0xDF0C, 0, kind)
                L.poke(0xF616, 0, gv)
                L.poke(0xDF6C, hp)
                L.run("4:A 1:-")
                state = L.h(0xDF00)
                L.run("100:-")
                seen.setdefault((f"state {state:X}", L.b(0xDF6C)), []).append(kind)
            print(g, "gauge", gv, "life", hp, "after:", seen)
    L = boot(g, two=True)
    L.run("30:-")
    L.poke(0xF618, 0, 0)
    L.poke(0xE06C, 52)
    L.run("4:-/A 60:-")
    print(g, "player 2, gauge 0: life", L.b(0xE06C), "gauges", L.h(0xF616), L.h(0xF618))
