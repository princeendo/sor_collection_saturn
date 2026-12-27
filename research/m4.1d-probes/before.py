"""Which song plays before each song in the recorded games of M4.1c, and for how long.

    OUT=/folder ./invenv.sh python research/m4.1d-probes/before.py [NAME...]

Needs the routes of M4.1c (research/m4.1c-routes, m4.1c-probes) and the library that
research/m4.1a-probes/build.sh puts into $OUT. Replays each route (no name: all) with
the sound driver's blocks taken (Z80 $0004 cleared) and keeps the songs and commands
that reach the driver ($1A8004). A line for each song: the one before it, how
long ago that was asked for, and the commands between, as FRAMES BEFORE:NUMBER.
"""

import sys
from pathlib import Path

sys.path.append(str(Path(__file__).resolve().parents[1] / "m4.1c-probes"))

from replay import ROUTES, header
from whole import Bot, unpack

BY_REGION = {"ntsc-u": "u", "ntsc-j": "j", "pal": "e"}
ENTRY = 0x1A8004


def requests(name: str) -> list[tuple[int, int, str]]:
    """(frame, D0's low word, "stage.section" in play) of the songs and commands."""
    text = (ROUTES / f"{name}.txt").read_text()
    options, _, _ = header(text)
    region = BY_REGION[options[-1]]
    bot = Bot(region, "--six-button" in options, "--hold-life" in options, False, 1)
    bot.lab.brk(ENTRY)
    z80 = bot.lab.l.lab_z()
    body = " ".join(x for x in text.splitlines() if not x.startswith("#"))
    out = []
    for one, two in unpack(body):
        bot.step(one, two)
        z80[4] = 0
        for frame, _, d, _, _ in bot.lab.hits():
            if d[0] & 0xFFFF < 0x200:
                stage, section = bot.ram.place()
                mode = bot.ram.h(0xFB00)
                where = f"{stage}.{section}" if mode in (0x0C, 0x0E) else f"m{mode:X}"
                out.append((frame, d[0] & 0xFFFF, where))
        bot.lab.clr()
    return out


def main() -> None:
    for name in sys.argv[1:] or sorted(p.stem for p in ROUTES.glob("*.txt")):
        old, between = None, []
        for frame, n, where in requests(name):
            if n < 0x100:
                between.append((frame, n))
                continue
            since = " ".join(f"{frame - f}:{c}" for f, c in between[-4:])
            was = f"after ${old[1]:X}, {frame - old[0]} frames, {since}" if old else ""
            print(f"{name} {frame} ${n:X} {where} {was}", flush=True)
            old, between = (frame, n), []


main()
