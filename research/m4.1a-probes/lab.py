# ruff: noqa: E741, SIM115
import ctypes as C
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
T = os.environ["OUT"] + "/"
P = f"{ROOT}/local/inputs/"
F = {
    "u": "streets-of-rage-3-usa.md",
    "e": "streets-of-rage-3-europe.md",
    "j": "bare-knuckle-3-japan.md",
}
B = dict(U=1, D=2, L=4, R=8, A=16, B=32, C=64, S=128, Z=256, Y=512, X=1024, M=2048)


class Ev(C.Structure):
    _fields_ = [(n, C.c_uint32) for n in ("frame", "pc", "addr", "old", "val")]


class Hit(C.Structure):
    _fields_ = [
        ("frame", C.c_uint32),
        ("pc", C.c_uint32),
        ("d", C.c_uint32 * 8),
        ("a", C.c_uint32 * 8),
        ("caller", C.c_uint32),
    ]


class Lab:
    def __init__(s, g="u", region=None, six=0, lagfree=1):
        s.g = g
        s.rom = open(P + F[g], "rb").read()
        s.l = l = C.CDLL(T + "lab.dylib")
        for n in ("w", "v", "cov", "brk", "z", "pic"):
            getattr(l, "lab_" + n).restype = C.POINTER(C.c_uint8)
        l.lab_ev.restype = C.POINTER(Ev)
        l.lab_hit.restype = C.POINTER(Hit)
        l.lab_size.restype = C.c_size_t
        l.lab_snd.restype = C.POINTER(C.c_uint16)
        l.lab_d0.restype = C.c_uint32
        l.lab_stat.restype = C.c_uint64
        if region is None:
            region = {"u": 0, "j": 1, "e": 2}[g]
        s.buf = C.create_string_buffer(s.rom, len(s.rom))
        l.lab_init(s.buf, len(s.rom), region, six, lagfree)
        s.wp = l.lab_w()
        s.log = []

    def run(s, t):
        """run_mdrt spans"""
        for x in t.split():
            n, b = x.split(":")
            b = (b + "/-").split("/")
            m = [sum(B[c] for c in q if c != "-") for q in b[:2]]
            s.log.append(x)
            if s.l.lab_run(int(n), *m):
                print("FAULT", hex(s.l.lab_fault()), "frame", s.f)
                return False
        return True

    f = property(lambda s: s.l.lab_frame())

    @property
    def w(s):
        return bytes(s.wp[:65536])

    def b(s, a):
        return s.wp[a & 0xFFFF]

    def h(s, a):
        return s.b(a) << 8 | s.b(a + 1)

    def sh(s, a):
        v = s.h(a)
        return v - 65536 if v > 32767 else v

    def q(s, a):
        return s.h(a) << 16 | s.h(a + 2)

    def poke(s, a, *v):
        for i, x in enumerate(v):
            s.wp[(a + i) & 0xFFFF] = x

    def save(s):
        b = C.create_string_buffer(s.l.lab_size())
        s.l.lab_save(b)
        # The state points into the ROM's buffer, which must live as long.
        return b, list(s.log), s.buf

    def load(s, b):
        s.l.lab_load(b[0])
        s.log = list(b[1])

    def watch(s, *a):
        s.l.lab_watch((C.c_uint16 * len(a))(*[x & 0xFFFF for x in a]), len(a))

    def ev(s):
        n = C.c_uint32()
        p = s.l.lab_ev(C.byref(n))
        r = [
            (p[i].frame, p[i].pc, p[i].addr, p[i].old, p[i].val) for i in range(n.value)
        ]
        return r

    def brk(s, *a):
        q = s.l.lab_brk()
        for x in a:
            q[x] = 1

    def hits(s):
        n = C.c_uint32()
        p = s.l.lab_hit(C.byref(n))
        return [
            (p[i].frame, p[i].pc, list(p[i].d), list(p[i].a), p[i].caller)
            for i in range(n.value)
        ]

    def snd(s):
        """Sound writes of the 68000 since the last call: (port, byte); 4 is the PSG."""
        n = C.c_uint32()
        p = s.l.lab_snd(C.byref(n))
        return [(p[i] >> 8, p[i] & 0xFF) for i in range(n.value)]

    def clr(s):
        s.l.lab_clr()

    def img(s):
        w, h = C.c_int(), C.c_int()
        p = s.l.lab_pic(C.byref(w), C.byref(h))
        return w.value, h.value, bytes(p[: w.value * h.value * 3])


def sheet(ims, fn, cols=4):
    """One PPM picture of ims, [(label, Lab.img())], and prints the labels."""
    cw, ch = 324, 244
    rows = (len(ims) + cols - 1) // cols
    out = bytearray(cols * cw * rows * ch * 3)
    for i, (label, (w, h, px)) in enumerate(ims):
        print("picture", i // cols + 1, i % cols + 1, label)
        for y in range(h):
            o = ((i // cols * ch + y) * cols * cw + i % cols * cw) * 3
            out[o : o + w * 3] = px[y * w * 3 : (y + 1) * w * 3]
    with open(T + fn.replace(".png", ".ppm"), "wb") as f:
        f.write(b"P6 %d %d 255\n" % (cols * cw, rows * ch) + out)
