# ruff: noqa: E501
from lab import Lab


def boot(g, sel="", six=0, lagfree=1, two=False, p2sel=""):
    """title -> menu -> select -> play. sel: spans on the select screen"""
    L = Lab(g, six=six, lagfree=lagfree)
    L.run("250:-")
    k = 0
    while L.h(0xFB00) != 0x1A:
        L.run("6:S 114:-")
        k += 1
        assert k < 20
    L.run("60:-")
    if two:
        L.run("6:D 20:-")
    L.run("6:S 180:-")
    assert L.h(0xFB00) == 0x16, hex(L.h(0xFB00))
    if sel:
        L.run(sel)
    L.run("6:S/S 20:-" if two else "6:S 20:-")
    while L.h(0xFB00) != 0x0E and L.f < 6000:
        L.run("6:S 54:-")
    return L


def hx(L, a, n):
    b = L.w[a : a + n]
    return "\n".join(
        f"{a + i:04x} " + b[i : i + 16].hex(" ", 2) for i in range(0, n, 16)
    )


def objs(L):
    o = []
    for a in list(range(0xDF00, 0xE700, 0x100)) + list(range(0xE700, 0xF200, 0x80)):
        if L.h(a) or L.h(a + 0xC):
            o.append(
                f"{a:04x} st{L.h(a):03x} ch{L.h(a + 12):03x} an{L.h(a + 14):03x} x{L.sh(a + 0x40)} y{L.sh(a + 0x44)} z{L.sh(a + 0x3C)} scr{L.sh(a + 0x20)},{L.sh(a + 0x24)} hp{L.b(a + 0x6C):02x}/{L.b(a + 0x6D):02x} lv{L.h(a + 0x8A):x} sc{L.q(a + 0x80):x} fl{L.b(a + 0x58):02x} g84={L.h(a + 0x84):x}"
            )
    return "\n".join(o)
