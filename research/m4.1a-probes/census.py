# ruff: noqa: B007, I001, SIM115
import collections
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from lab import F, P, T

R = {g: open(P + F[g], "rb").read() for g in "uej"}
A = {
    "u": dict(
        nv=0x1452,
        nr=0x1464,
        en=0x1592,
        kos=0x185E,
        ln=0x30E42,
        le=0x30E5C,
        q=0x129A,
        plc=0x1710,
        plc2=0x1740,
        qt=0x12C2,
        pt=0x192E,
    ),
    "j": dict(
        nv=0x2424,
        nr=0x2436,
        en=0x2564,
        kos=0x2830,
        ln=0x320F8,
        le=0x32112,
        q=0x2284,
        plc=0x26E2,
        plc2=0x2712,
    ),
}
A["e"] = A["u"]


def s16(v):
    return v - 65536 if v > 32767 else v


def callers(r, t):
    o = []
    for a in range(0x200, 0x1A8000, 2):
        w = r[a] << 8 | r[a + 1]
        if (
            (w in (0x4EB9, 0x4EF9) and int.from_bytes(r[a + 2 : a + 6], "big") == t)
            or (
                w in (0x6100, 0x6000, 0x4EBA, 0x4EFA)
                and a + 2 + s16(int.from_bytes(r[a + 2 : a + 4], "big")) == t
            )
            or (
                (w >> 8) in (0x61, 0x60)
                and w & 0xFF
                and a + 2 + (w & 0xFF if w & 0xFF < 128 else (w & 0xFF) - 256) == t
            )
        ):
            o.append(a)
    return o


def lea_before(r, a, reg, n=60):
    """the last immediate load of reg before a, going back"""
    add = None
    for b in range(a - 2, a - n, -2):
        w = r[b] << 8 | r[b + 1]
        if w == 0xD0F9 + 0x200 * reg and add is None:
            p = int.from_bytes(r[b + 2 : b + 6], "big")
            if p + 2 < len(r):
                add = s16(int.from_bytes(r[p : p + 2], "big"))
                continue
        if add is not None and w == 0x41F9 + 0x200 * reg:
            return int.from_bytes(r[b + 2 : b + 6], "big") + add
        w = r[b] << 8 | r[b + 1]
        if w in (0x41F9 + 0x200 * reg, 0x207C + 0x200 * reg):
            return int.from_bytes(r[b + 2 : b + 6], "big")
        if w == 0x41FA + 0x200 * reg:
            return b + 2 + s16(int.from_bytes(r[b + 2 : b + 4], "big"))
        if w == 0x4E75:
            return None


if __name__ == "__main__":
    for g in "uej":
        r = R[g]
        st = collections.defaultdict(set)
        for k in ("nv", "nr", "en", "kos", "ln", "le", "q", "plc", "plc2"):
            c = callers(r, A[g][k])
            miss = []
            for a in c:
                x = (
                    lea_before(r, a, {"ln": 5, "le": 5}.get(k, 0))
                    if k not in ("q", "plc", "plc2")
                    else None
                )
                if x is None:
                    miss.append(a)
                elif k in ("nv", "nr"):
                    st["nem"].add(x)
                elif k == "en":
                    st["eni"].add(x)
                elif k in ("ln", "le"):
                    n = int.from_bytes(r[x : x + 2], "big") + 1
                    x += 2
                    if n > 40:
                        miss.append(a)
                        continue
                    for i in range(n):
                        if k == "ln":
                            st["nem"].add(int.from_bytes(r[x + 4 : x + 8], "big"))
                            x += 8
                        else:
                            st["eni"].add(int.from_bytes(r[x + 4 : x + 8], "big"))
                            x += 10
            print(g, k, len(c), "without address:", [hex(m) for m in miss])
        qt = A[g].get("qt") or r.find(R["u"][0x12C2 : 0x12C2 + 8])
        qt = {"u": 0x12C2, "e": 0x12C2, "j": r.find(bytes.fromhex("40200000"), 0x2284)}[
            g
        ]
        i = 0
        while True:
            c = int.from_bytes(r[qt + 8 * i : qt + 8 * i + 4], "big")
            x = int.from_bytes(r[qt + 8 * i + 4 : qt + 8 * i + 8], "big")
            if (
                c & 0x4000FFC0 ^ c & 0x4000FFFC
                or not c & 0x40000000
                or not 0x100000 <= x < 0x300000
            ):
                break
            st["nem"].add(x)
            i += 1
        pt = {"u": 0x192E, "e": 0x192E, "j": 0}[g] or int.from_bytes(
            r[0x26E2 + 6 : 0x26E2 + 8], "big"
        ) + 0x26E2 + 6
        m = 0
        while m * 2 < int.from_bytes(r[pt : pt + 2], "big"):
            y = pt + int.from_bytes(r[pt + 2 * m : pt + 2 * m + 2], "big")
            n = int.from_bytes(r[y : y + 2], "big")
            m += 1
            for q in range(n + 1):
                st["nem"].add(int.from_bytes(r[y + 2 + 6 * q : y + 6 + 6 * q], "big"))
        print(g, "queue table", hex(qt), i, "plc table", hex(pt), m)
        print(
            {k: len(v) for k, v in st.items()},
            [hex(x) for k in st for x in st[k] if x >= len(r)],
        )
        json.dump({k: sorted(v) for k, v in st.items()}, open(T + f"st_{g}.json", "w"))
