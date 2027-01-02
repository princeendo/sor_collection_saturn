"""SoR2: the pause menu's rule against the program counter at $007802.

M2.3-pause-timeover. Run from the repository's root with the USA cartridge in
local/inputs; builds and writes under build/scan.
"""

import random
import subprocess
from pathlib import Path

B = Path("build/scan")
B.mkdir(parents=True, exist_ok=True)
MD = "tools/host_ref/mdrt/"
s = "static unsigned g_paused;\n" + Path(MD + "run_mdrt.c").read_text()
s = s.replace(
    "    pc &= 0xFFFFFFu;\n",
    "    pc &= 0xFFFFFFu;\n    if (pc == 0x7802u) g_paused = g_cover_frame;\n",
    1,
)
s = s.replace(
    "fputc('\\n', frame_extra);",
    'fprintf(frame_extra, " %u\\n", g_paused == frame);',
    1,
)
assert "g_paused = " in s and "g_paused == " in s
(B / "scan.c").write_text(s)
subprocess.run(
    [
        "clang",
        "-std=c11",
        "-O2",
        "-DMDRT_TRACE_HOOK",
        "-I" + MD,
        str(B / "scan.c"),
        *(f"{MD}{n}.c" for n in ("m68k", "md_bus", "md_vdp", "md_render", "md_dac")),
        "-o",
        str(B / "scan"),
    ],
    check=True,
)


def steps(p):
    return " ".join(
        x for x in Path(p).read_text().splitlines() if not x.startswith("#")
    ).split()


LATE = """
300:- 300:- 300:- 12:S 200:- 12:S 200:- 12:S 200:- 12:S
300:- 12:S 20090:- 4:S 16:- 4:S 400:-
"""
late = LATE.split()
routes = {
    p.stem: steps(p)
    for d in ("2.2a", "2.3-demo", "2.3-audio")
    for p in Path(f"research/m{d}-routes").glob("*.txt")
}
routes["timeover"] = late
random.seed(5)
for name, src, gap in (
    ("1p-brawl", routes["1p-brawl"], 250),
    ("timeover", late, 400),
    ("continue-gameover", routes["continue-gameover"], 400),
):
    ticks = [b for x in src for n, b in [x.split(":")] for _ in range(int(n))]
    i = 1700
    while i < len(ticks) - 10:
        for k in range(i, i + 3):
            p1, *p2 = ticks[k].split("/")
            ticks[k] = "/".join(["S" if p1 == "-" or "S" in p1 else p1 + "S", *p2])
        i += random.randint(4, gap)
    routes["start-" + name] = [f"1:{b}" for b in ticks] + (
        ["4000:-"] if name == "timeover" else []
    )
total = [0, 0, 0]
for name, route in routes.items():
    (B / "r.txt").write_text(" ".join(route))
    subprocess.run(["rm", "-rf", str(B / "run")], check=True)
    subprocess.run(
        [
            str(B / "scan"),
            "--script",
            str(B / "r.txt"),
            "--lag-free",
            "--pc-cover",
            "/dev/null",
            "--frame-extra",
            str(B / "x.txt"),
            "FC3F,FC02,FC03,FA4A,FA4B,FA4E,FA4F",
            *([] if "gameover" in name else ["--hold-life"]),
            "--no-ppm",
            "ntsc-u",
            "local/inputs/streets-of-rage-2-usa.md",
            str(B / "run"),
        ],
        check=True,
        stdout=subprocess.DEVNULL,
    )
    rows = [x.split() for x in (B / "x.txt").read_text().splitlines()]
    rule = [
        int(r[6] + r[7], 16) & 0x7C == 0x14
        and r[5] != "00"
        and r[8:12] == ["07", "80", "00", "00"]
        for r in rows
    ]
    over = sum(r[5] != "00" and r[8:12] == ["07", "80", "00", "02"] for r in rows)
    got = [
        len(rows),
        sum(a != (r[12] == "1") for a, r in zip(rule, rows, strict=True)),
        sum(b and not a for a, b in zip([False, *rule], rule, strict=False)),
    ]
    print(name, *got, "time over with the byte up:", over, flush=True)
    total = [a + b for a, b in zip(total, got, strict=True)]
print(len(routes), "runs, ticks, differ, pauses:", *total)
