# ruff: noqa: SIM115
import ctypes as C
import json

from census import A, R
from lab import Lab, T

from tools.pack import enigma, nemesis

tot = {}
for g in "uej":
    st = json.load(open(T + f"st_{g}.json"))
    dy = json.load(open(T + f"dy_{'u' if g == 'e' else g}.json"))
    r = R[g]
    L = Lab(g)
    L.run("5:-")
    s = L.save()
    L.l.lab_brk()
    for k in ("nem", "eni"):
        al = sorted(set(st[k]) | set(dy[k]))
        assert al[-1] < len(r)
        bad = []
        pk = un = 0
        for x in al:
            L.load(s)
            for i in range(0xF000):
                L.wp[i] = 0xA5
            d = (C.c_uint32 * 8)()
            a = (C.c_uint32 * 8)()
            oa = (C.c_uint32 * 8)()
            a[0] = x
            if k == "nem":
                a[4] = 0xFFFF0000
                pc = A[g]["nr"]
            else:
                a[1] = 0xFFFF0000
                pc = A[g]["en"]
            ok = L.l.lab_call(pc, d, a, oa)
            try:
                out, n = (nemesis if k == "nem" else enigma).unpack(r, x)
            except Exception as e:
                bad.append((hex(x), repr(e)[:50], ok))
                continue
            w = L.w
            same = (
                ok
                and w[: len(out)] == out
                and w[len(out) : len(out) + 4] == b"\xa5" * 4
            )
            end = (oa[0] & 0xFFFFFF) - x if k == "eni" else n
            if not same or end not in (n, n + 1):
                bad.append((hex(x), len(out), n, end, ok))
            pk += n
            un += len(out)
        print(
            g,
            k,
            "streams",
            len(al),
            "static",
            len(set(st[k])),
            "runs",
            len(set(dy[k])),
            "packed",
            pk,
            "unpacked",
            un,
            "range",
            hex(al[0]),
            hex(al[-1]),
            "BAD",
            len(bad),
            bad[:6],
            flush=True,
        )
