# ruff: noqa: B007, SIM115
import json
import random
import sys

from census import A
from lab import Lab, T

g = sys.argv[1]
a = A[g]
kind = {a["nv"]: "nem", a["nr"]: "nem", a["en"]: "eni", a["kos"]: "kos"}
S = {"nem": set(), "eni": set(), "kos": set()}
args = {}


def take(L):
    for f, pc, d, ar, c in L.hits():
        S[kind[pc]].add(ar[0])
        args.setdefault((kind[pc], ar[0]), (pc, d[0] & 0xFFFF, ar[1], ar[4], c))
    L.clr()


L = Lab(g)
L.brk(*[a[k] for k in ("nv", "nr", "en", "kos")])
L.run("9000:-")
take(L)  # attract


def menu():
    L = Lab(g)
    L.brk(*[a[k] for k in ("nv", "nr", "en", "kos")])
    L.run("250:-")
    while L.h(0xFB00) != 0x1A:
        L.run("6:S 114:-")
    L.run("120:-")
    return L


L = menu()
m = L.save()
for n in (2, 3):
    L.load(m)
    for _ in range(n):
        L.run("4:D 20:-")
    L.run("6:S 400:-")
    for _ in range(20):
        L.run("6:S 60:-")
    L.run("600:R")
    take(L)
nsec = [3, 3, 3, 3, 8, 8, 5, 4]
# Japan's table of scenes has no entry $E: its address is 0.
for ec in range(14 if g == "j" else 15):
    L.load(m)
    L.poke(0x88EC, 0, ec)
    L.poke(0xFB00, 0, 0x24)
    L.poke(0xFB06, 0, 0)
    L.poke(
        0xFB04,
        0,
        0,
    )
    L.poke(0xFB02, 0, 0)
    L.poke(0xDF00, 0, 2)
    if not L.run("3500:-"):
        print(g, "scene", ec, "fault")
    take(L)
for mode in (0x2C, 0x34, 0x36, 0x38, 0x3A, 0x3C, 0x3E, 0x40, 0x42, 0x44, 0x46, 0x48):
    L.load(m)
    L.poke(0xFB00, 0, mode)
    L.poke(0xFB06, 0, 0)
    if not L.run("1500:-"):
        print(g, "mode", hex(mode), "fault")
    take(L)
random.seed(2)
for st in range(8):
    for sec in range(nsec[st]):
        L.load(m)
        L.poke(0xFB04, 0, st)
        L.poke(0xFB02, 0, sec)
        L.poke(0xFB00, 0, 0x0C)
        L.poke(0xFF18, 0, 6, 0xFF, 0xFF)
        L.poke(0xDF0C, 0, 6)
        L.poke(0xDF00, 0, 0x58)
        L.poke(0xFB06, 0, 0)
        ok = L.run("200:-")
        for i in range(150):
            L.poke(0xDF6C, 52)
            if not ok:
                break
            ok = L.run(
                "10:" + random.choice(["R", "R", "RB", "B", "A", "U", "D", "RC"])
            )
        if not ok:
            print(g, "st", st, sec, "fault")
        take(L)
st = json.load(open(T + f"st_{g}.json"))
for k in S:
    print(
        g,
        k,
        "seen in runs",
        len(S[k]),
        "not in the static list",
        [hex(x) for x in sorted(S[k] - set(st.get(k, [])))],
    )
json.dump({k: sorted(v) for k, v in S.items()}, open(T + f"dy_{g}.json", "w"))
