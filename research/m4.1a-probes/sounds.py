# ruff: noqa: B007
import collections
import random
import sys

from lab import Lab

g = sys.argv[1]
q = {"u": 0x326E, "e": 0x326E, "j": 0x4184}[g]
wh = {"u": (0x3F166, 0x41E18), "e": (0x3F166, 0x41E18), "j": ()}[g]
L = Lab(g)
L.brk(0x1A8004, q, *wh)
D = collections.Counter()
Q = collections.Counter()
W = set()
where = ""
z = L.l.lab_z()


def go(t):
    for x in t.split():
        n, b = x.split(":")
        for i in range(int(n)):
            if not L.run("1:" + b):
                return
            z[4] = 0


def take():
    for f, pc, d, a, c in L.hits():
        if pc == 0x1A8004:
            D[d[0] & 0xFFFF] += 1
        elif pc == q:
            Q[d[0]] += 1
        else:
            W.add((hex(pc), where))
    L.clr()


go("6000:-")
take()
at = dict(D)
print(g, "attract d0", sorted(map(hex, D)))


def menu():
    L.l.lab_init(L.buf, len(L.rom), {"u": 0, "j": 1, "e": 2}[g], 0, 1)
    go("250:-")
    while L.h(0xFB00) != 0x1A:
        go("6:S 114:-")
    go("120:-")


menu()
m = L.save()
take()
seen = set(D)  # attract and the menu; the sound test below is left out
# sound test wrap
while L.h(0xF61E) != 4:
    go("4:D 20:-")
go("6:S 120:-")
for row in (2, 3, 4):
    go("4:D 12:-" if row > 2 else "4:D 12:- 4:D 12:-")
    a = 0xFF08 + 2 * row
    v = []
    for k in range(180):
        go("2:R 4:-")
        v.append(L.h(a))
    print(" options row", row, "max", max(v), "min", min(v))
    take()
    go("4:C 4:-")
    take()
random.seed(2)
nsec = [3, 3, 3, 3, 8, 8, 5, 4]
D.clear()
Q.clear()
per = {}
for st in range(8):
    for sec in range(nsec[st]):
        L.load(m)
        where = f"{st}.{sec}"
        L.poke(0xFB04, 0, st)
        L.poke(0xFB02, 0, sec)
        L.poke(0xFB00, 0, 0x0C)
        L.poke(0xFF18, 0, 6, 0xFF, 0xFF)
        L.poke(0xDF0C, 0, 6)
        L.poke(0xDF00, 0, 0x58)
        L.poke(0xFB06, 0, 0)
        b = set(D)
        go("60:-")
        h = [
            d[0] & 0xFFFF
            for f, pc, d, a, c in L.hits()
            if pc == 0x1A8004 and d[0] & 0xFF00 == 0x100
        ]
        per[where] = [hex(x) for x in h]
        for i in range(100):
            L.poke(0xDF6C, 52)
            go("10:" + random.choice(["R", "R", "RB", "B", "A", "U", "D", "RC"]))
        take()
print(" music at the start of each section", per)
print(
    " play d0 classes",
    {
        hex(k): sorted(hex(x & 0xFF) for x in D if x & 0xFF00 == k)
        for k in sorted({x & 0xFF00 for x in D})
    },
)
print(" queue longs", sorted(map(hex, Q)))
print(" where", sorted(W))
seen |= set(D)
print(" music seen", g + ":", *(f"{n:X}" for n in sorted(seen) if n >> 8 == 1))
