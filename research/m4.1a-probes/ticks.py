import collections
import random
import sys

from lab import Lab

g = sys.argv[1]
ent = {"u": 0x92E, "e": 0x92E, "j": 0x1BE0}[g]
chk = ent + 8
nsec = [3, 3, 3, 3, 8, 8, 5, 4]
L = Lab(g, lagfree=0)
z = L.l.lab_z()
L.run("500:-")
i = 0
while L.h(0xFB00) != 0x1A:
    L.run("6:S 114:-")
L.run("120:-")
m = L.save()
L.brk(ent, chk)
tot = collections.Counter()
for st in range(8):
    for sec in range(nsec[st]):
        if st >= 6 and sec == 0:
            continue
        random.seed(4)
        L.load(m)
        L.clr()
        L.poke(0xFB04, 0, st)
        L.poke(0xFB02, 0, sec)
        L.poke(0xFB00, 0, 0x0C)
        L.poke(0xFF18, 0, 6, 0, 8)
        for o, c in ((0xDF00, 6), (0xE000, 8)):
            L.poke(o + 12, 0, c)
            L.poke(o, 0, 0x58)
        L.poke(0xFB06, 0, 0)
        md = {}
        vdp1 = {}
        start = L.f
        ok = True
        for i in range(3000):
            if i % 8 == 0:
                b = (
                    random.choice(["R", "R", "RB", "B", "A", "U", "D", "RC"])
                    + "/"
                    + random.choice(["R", "R", "RB", "B", "A", "U", "D", "RC"])
                )
            L.poke(0xDF6C, 52)
            L.poke(0xE06C, 52)
            ok = L.run("1:" + b)
            if "silent" not in sys.argv:  # u|j|e [silent]: the Z80 answers or not
                z[4] = 0
            md[L.f] = L.h(0xFB00)
            vdp1[L.f] = (
                f"PC ${L.l.lab_pc():06X} SR ${L.l.lab_stat(6):04X} "
                f"VDP register 1 ${L.l.lab_stat(7):02X} DMA left {L.l.lab_stat(8)}"
            )
            if not ok:
                break
        h = L.hits()
        fr = {x[0] for x in h if x[1] == ent}
        caller = {x[0]: x[4] for x in h if x[1] == ent}
        pl = [f for f in md if md[f] == 0xE]
        miss = sum(f not in fr for f in pl)
        for f in pl:
            if f not in fr:
                print(
                    f"\nno handler: {st}.{sec} frame {f - start}, mode "
                    f"${md[f - 1]:02X} before, {vdp1[f]}, "
                    f"next handler from ${caller.get(f + 1, 0):06X}"
                )
        late = sum(
            1 for x in h if x[1] == chk and x[2][1] & 0xFF == 0 and md.get(x[0]) == 0xE
        )
        tot["play"] += len(pl)
        tot["late"] += late
        tot["miss"] += miss
        print(f"{st}.{sec}:{len(pl)}/{late}/{miss}", end=" ", flush=True)
print(g, dict(tot))
