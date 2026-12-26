"""Late ticks and frames without a VBlank handler under the lag-free reference.

lost_ticks.py u|j|e [plain]: 6,000 frames of attract, one and two players, with the Z80
answering (its flag cleared each frame) and not. plain: with the wait test that
SoR1 and SoR2 keep, which is how the reference was before M4.1a.
"""

import random
import sys

from lab import Lab

from common import boot

g = sys.argv[1]
LAG_FREE = 2 if "plain" in sys.argv else 1
ENTRY = 0x1BE0 if g == "j" else 0x92E
BUTTONS = ["-", "R", "R", "RB", "B", "BC", "A", "L", "D", "U", "R", "RC"]


def count(kind: str, answered: bool) -> str:
    lab = (
        Lab(g, lagfree=LAG_FREE)
        if kind == "attract"
        else boot(g, two=kind == "two players", lagfree=LAG_FREE)
    )
    z80 = lab.l.lab_z()
    lab.brk(ENTRY, ENTRY + 8)
    lab.clr()
    random.seed(5)
    first, play, pads = lab.f + 1, 0, "-"
    for i in range(6000):
        if kind != "attract":
            if i % 8 == 0:
                pads = random.choice(BUTTONS) + "/" + random.choice(BUTTONS)
            for obj in (0xDF00, 0xE000):  # held life
                if lab.h(0xFB00) == 0x0E and lab.h(obj) < 0x5A:
                    lab.poke(obj + 0x6C, 52)
        assert lab.run("1:" + pads)
        if answered:
            z80[4] = 0
        play += lab.h(0xFB00) == 0x0E
    hits = lab.hits()
    late = [h[0] for h in hits if h[1] == ENTRY + 8 and h[2][1] & 0xFF == 0]
    seen = {h[0] for h in hits if h[1] == ENTRY}
    none = [f for f in range(first, lab.f + 1) if f not in seen]
    p2 = lab.h(0xFF1A) != 0xFFFF
    return (
        f"{g} {kind}, Z80 {'answers' if answered else 'silent'}: late {len(late)} "
        f"{late[:5]}, no handler {len(none)} {none[:5]}, in play {play}, "
        f"player 2 {'in' if p2 else 'out'}, giveups {lab.l.lab_stat(1)}"
    )


for kind in ("attract", "one player", "two players"):
    for answered in (False, True):
        print(count(kind, answered), flush=True)
