# ruff: noqa: SIM108, SIM115
import ctypes as C
import json
import struct

from census import A, R
from lab import Lab, T


def unpack0(rom, offset, mask0, base=0):
    ib, flags, step, fixed = struct.unpack_from(">BBHH", rom, offset)
    p = offset + 6
    d5 = rom[p] << 8 | rom[p + 1]
    p += 2
    d6 = 16

    def refill():
        nonlocal d5, d6, p
        if d6 < 9:
            d6 += 8
            d5 = (d5 << 8 | rom[p]) & 0xFFFF
            p += 1

    def take(n):
        nonlocal d6
        v = d5 >> (d6 - n) & ((1 << n) - 1)
        d6 -= n
        refill()
        return v

    def inline():
        nonlocal d6, d5, p
        w = 0
        for i, f in enumerate((0x8000, 0x4000, 0x2000, 0x1000, 0x800)):
            if flags >> (4 - i) & 1:
                d6 -= 1
                if d5 >> d6 & 1:
                    w += f
        m = (1 << ib) - 1 if ib else mask0
        if d6 < ib:
            k = ib - d6
            v = (d5 << k | rom[p] >> (8 - k)) & 0xFFFF & m
            d6 += 16 - ib
            d5 = rom[p] << 8 | rom[p + 1]
            p += 2
            return w + v
        if d6 == ib:
            v = d5 & m
            d6 = 16
            d5 = rom[p] << 8 | rom[p + 1]
            p += 2
            return w + v
        v = (d5 >> (d6 - ib)) & m
        d6 -= ib
        refill()
        return w + v

    out = []
    while True:
        # the game peeks 7 bits, then takes 6 or 7
        if d5 >> (d6 - 1) & 1:
            n = 7
        else:
            n = 6
        v = take(n)
        if n == 6:
            c = (v & 15) + 1
            if v >> 4 & 1:
                out += [fixed] * c
            else:
                out += [step + i for i in range(c)]
                step += c
            continue
        mode = v >> 4 & 3
        c = (v & 15) + 1
        if mode == 3:
            if c == 16:
                break
            out += [inline() for _ in range(c)]
        else:
            w = inline()
            out += [w + i * (0, 1, -1)[mode] for i in range(c)]
    return struct.pack(f">{len(out)}H", *(x & 0xFFFF for x in out))


if __name__ == "__main__":
    for g in "uj":
        r = R[g]
        st = json.load(open(T + f"st_{g}.json"))
        dy = json.load(open(T + f"dy_{g}.json"))
        al = sorted(set(st["eni"]) | set(dy["eni"]))
        L = Lab(g)
        L.run("5:-")
        s = L.save()
        z = [x for x in al if r[x] == 0]
        print(g, "streams with index 0:", [(hex(x), r[x : x + 6].hex()) for x in z])
        i = r.find(
            bytes.fromhex("0001000300070 00f001f".replace(" ", "")), 0x1000, 0x4000
        )
        m0 = int.from_bytes(r[i - 2 : i], "big")
        print("mask table", hex(i), "word before", hex(m0))
        bad = 0
        for x in al:
            L.load(s)
            for i in range(0xF000):
                L.wp[i] = 0xA5
            d = (C.c_uint32 * 8)()
            a = (C.c_uint32 * 8)()
            oa = (C.c_uint32 * 8)()
            a[0] = x
            a[1] = 0xFFFF0000
            L.l.lab_call(A[g]["en"], d, a, oa)
            o = unpack0(r, x, m0)
            w = L.w
            if w[: len(o)] != o:
                bad += 1
                print(hex(x), "differs")
        print(g, len(al), "streams, model with the quirk: bad", bad)
