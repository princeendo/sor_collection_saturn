# ruff: noqa: B007
from lab import Lab, sheet

ims = []
for g in "uej":
    L = Lab(g)
    L.run("250:-")
    while L.h(0xFB00) != 0x1A:
        L.run("6:S 114:-")
    L.run("120:-")
    while L.h(0xF61E) != 6:
        L.run("4:D 20:-")
    L.run("10:UB 6:UBS 120:-")
    print(g, hex(L.h(0xFB00)), "f525", L.b(0xF525))
    ims.append((f"{g} options", L.img()))
    s = L.save()
    base = L.w
    for row in range(9):
        L.load(s)
        for _ in range(row):
            L.run("4:D 12:-")
        b = L.w
        vals = []
        for k in range(9):
            L.run("4:R 12:-")
            w = L.w
            vals.append(
                {
                    f"{a:04x}": w[a]
                    for a in list(range(0xFF04, 0xFF48))
                    + list(range(0xFB00, 0xFB20))
                    + [0xF525]
                    if w[a] != b[a]
                }
            )
        ks = sorted({k for v in vals for k in v})
        print(
            "  row",
            row,
            {k: [v.get(k, b[int(k, 16)]) for v in vals] for k in ks},
            "mode",
            hex(L.h(0xFB00)),
        )
sheet(ims, "opt.png", 3)
