"""What each route of M4.1c reaches, from work RAM after every frame.

reached.py [NAME...]: replays the scripts in the probes' library and prints, for each,
the sections with the frame they begin at, the modes and scenes, the characters, the
kinds of enemy, the weapons held ($011B50), the lives lost, and the choices.
"""

from __future__ import annotations

import sys

from replay import ROUTES, header
from whole import P1, P2, PLAY, SLOTS, Bot, unpack

BY_REGION = {"ntsc-u": "u", "ntsc-j": "j", "pal": "e"}


def reach(name: str) -> None:
    text = (ROUTES / f"{name}.txt").read_text()
    options, _, _ = header(text)
    hold, six = "--hold-life" in options, "--six-button" in options
    bot = Bot(BY_REGION[options[-1]], six, hold, False, 1)
    ram = bot.ram
    sections, modes, scenes = [], [], []
    who = (set[int](), set[int]())
    kinds, states, arms = set[int](), set[int](), set[int]()
    lost, was = [0, 0], [0, 0]
    ways, doors, over = set[int](), [], 0
    place = None
    body = " ".join(x for x in text.splitlines() if not x.startswith("#"))
    frame = 0
    for one, two in unpack(body):
        bot.step(one, two)
        frame += 1
        mode = ram.h(0xFB00)
        if not modes or modes[-1] != mode:
            modes.append(mode)
            if mode == 0x26:
                scenes.append(ram.h(0x88EC))
        if mode != PLAY:
            continue
        if ram.place() != place:
            place = ram.place()
            sections.append((place, frame))
            if place == (5, 0) or (place[0] == 5 and ram.b(0x88E3) not in doors):
                doors.append(ram.b(0x88E3))
        ways.add(ram.b(0xFB08))
        over |= ram.b(0xF518)
        for i, p in enumerate((P1, P2)):
            state = ram.h(p)
            states.add(state)
            if 0 < state < 0x5A:
                who[i].add(ram.h(p + 0x0C))
            if state:
                lives = ram.h(p + 0x8A)
                lost[i] += (was[i] - lives) & 0xFFFF == 1
                was[i] = lives
        for a in range(0xE700, 0xF100, 0x80):  # a weapon in the hand is in state 4
            kind, owned = ram.h(a + 12), ram.h(a + 0x70) in (P1, P2)
            if ram.h(a) == 4 and owned and 0x58 <= kind <= 0x64:
                arms.add(kind)
        kinds |= {ram.h(s + 0x0C) for s in SLOTS if ram.h(s)}
    print(f"{name}: {frame} frames")
    print("  sections", " ".join(f"{s}.{n}:{f}" for (s, n), f in sections))
    print("  way", *sorted(ways - {0}), "| doors", *sorted(set(doors) - {0}), end=" | ")
    print(f"timer {ram.h(0x88EA)}, F1 {ram.b(0x88F1)}, F2 {ram.b(0x88F2)}", end=" | ")
    print("scenes", " ".join(f"{s:X}" for s in scenes), "| GAME OVER", over)
    print("  modes", " ".join(f"{m:02X}" for m in sorted(set(modes))))
    print("  characters", *(sorted(w) for w in who), "lives lost", *lost, end=" | ")
    print("player states", " ".join(f"{s:X}" for s in sorted(states)))
    print("  kinds", " ".join(f"{k:X}" for k in sorted(kinds)), end=" | ")
    print("weapons held", " ".join(f"{k:X}" for k in sorted(arms)), flush=True)


if __name__ == "__main__":
    for name in sys.argv[1:] or sorted(p.stem for p in ROUTES.glob("*.txt")):
        reach(name)
