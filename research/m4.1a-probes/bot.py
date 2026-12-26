"""The bot's rule, tried from each stage's start, life held, on the three cartridges.

bot.py [EDITION[STAGE]...] [FRAMES]. It stops at the ranking, when the time is over, or
when neither the section, the place reached nor the enemies' sum of life changed for
12,000 frames. The last lines give, for each kind and state seen in the six slots:
frames, frames with +$58 bit 7 set, and the times life fell in it.
"""

import collections
import sys

from common import boot

SLOTS = range(0xE100, 0xE700, 0x100)
STALL = 12000


def pad(lab, tick, still):
    """The buttons for this frame, from work RAM alone; still: frames without change."""
    x, y, facing = lab.sh(0xDF40), lab.sh(0xDF44), lab.b(0xDF0F) & 1
    screen = lab.sh(0xF710)
    if lab.h(0xDF00) >= 0x58:  # initials for the ranking ($62), or not in play
        return "C" * (tick % 40 < 4) or "-"
    place = lab.h(0xFB04), lab.h(0xFB02)
    if place == (2, 1):  # lead the digger left, through the walls
        return "L" + "B" * (tick % 40 < 4)
    if place == (6, 3):  # its enemy has no slot; it hangs from above
        dx, dy = lab.sh(0xEC40) - x, lab.sh(0xEC44) - y
        out = "R" * (dx > 40) + "L" * (dx < -40) + "D" * (dy > 4) + "U" * (dy < -4)
        return "C" if tick % 400 < 4 else out or "B" * (tick % 12 < 4) or "-"
    there = []
    for a in SLOTS:
        if lab.h(a) not in (0, 8) and lab.b(a + 0x58) & 0x80:
            there.append((lab.sh(a + 0x40) - x, lab.sh(a + 0x44) - y, lab.sh(a + 0x3C)))
        if lab.h(a) in (0x0C, 0x0E) and lab.h(0xDF00) in (0x16, 0x1A):
            return "B" if tick % 12 < 4 else "-"  # held: hit it, do not throw it
    near = min(there, key=lambda d: abs(d[0]) + 2 * abs(d[1]), default=(999, 0, 0))
    dx, dy, height = near
    to, away = ("R", "L") if dx > 0 else ("L", "R")
    tap = tick % 40 < 4
    kick = "C" * tap + "B" * (16 <= tick % 40 < 20)
    if still > 240 and height < -16 and abs(dx) < 90 and still // 480 % 2:
        return to + kick  # it stands above the ground
    if still > 240:  # in the way: around it, over it, through it; or let it come
        ways = [to + "D", to + "U", to + kick, to + "B" * tap]
        ways += [away + "D"] * 3 + [away + "U"] * 3 if there else []
        way = still // 120 % (len(ways) + 2)
        if way < len(ways):
            return ways[way]
    if not -8 <= x + dx - screen <= 328:
        return to
    out = "D" * (dy > 4) + "U" * (dy < -4)
    if abs(dx) > 44:
        return out + to
    if abs(dx) < 14:
        return out + away
    if out:
        return out
    if (dx > 0) != bool(facing):
        return to
    return "B" if tick % 12 < 4 else "-"


def play(g, stage, frames, seen):
    """Play from a stage's start; prints the places reached and what is there."""
    lab = boot(g)
    lab.poke(0xFB02, 0, 0, 0, stage)
    lab.poke(0xFB06, 0, 0)
    lab.poke(0xFB00, 0, 0x0C)
    begin, last, mark, path = lab.f, lab.f, None, []
    was, before = {}, ""
    while lab.f - begin < frames and lab.f - last < STALL:
        mode = lab.h(0xFB00)
        if mode in (0x34, 0x36):
            break
        before = f"${mode:02X}, scene {lab.h(0x88EC):X}"
        if mode != 0x0E:
            lab.run("4:C 36:-")
            last = lab.f
            continue
        place, x = f"{lab.h(0xFB04)}.{lab.h(0xFB02)}", lab.sh(0xDF40)
        if not path or path[-1][0] != place:
            path.append([place, 0])
        if lab.h(0xDF00) < 0x58:
            lab.poke(0xDF6C, 52)
        lab.poke(0xDF8A, 0, 2)
        used = [a for a in (*SLOTS, 0xEC00) if lab.h(a)]
        now = place, sum(lab.b(a + 0x6C) + 52 * lab.h(a + 0x8A) for a in used)
        if now != mark or path[-1][1] < x < 0x7000:
            mark, last = now, lab.f
            path[-1][1] = max(path[-1][1], x) if x < 0x7000 else path[-1][1]
        lab.run("1:" + pad(lab, lab.f, lab.f - last))
        for a in SLOTS:
            kind, state = lab.h(a + 0x0C), lab.h(a)
            life = lab.b(a + 0x6C) + 52 * lab.h(a + 0x8A)
            if state:
                seen[kind, state][0] += 1
                seen[kind, state][1] += lab.b(a + 0x58) >> 7
            old = was.get(a, (0, 0, 0))
            if old[1] and old[0] == kind and life < old[2]:
                seen[old[:2]][2] += 1
            was[a] = kind, state, life
    why = "stalled" if lab.f - last >= STALL else "time over"
    if lab.h(0xFB00) in (0x34, 0x36):
        why = f"ranking after {before}"
    walk = " ".join(f"{p}:{x}" for p, x in path)
    print(g, stage, "frames", lab.f - begin, why, walk, end=" | ")
    print("player", lab.sh(0xDF40), lab.sh(0xDF44), f"{lab.h(0xDF00):02X}", end=" | ")
    for a in SLOTS:
        if lab.h(a):
            where = f"{lab.sh(a + 0x40)},{lab.sh(a + 0x44)},{lab.sh(a + 0x3C)}"
            print(f"kind {lab.h(a + 12):02X} state {lab.h(a):02X} at {where}", end=" ")
            life = f"life {lab.b(a + 0x6C)} and {lab.h(a + 0x8A)} bars"
            print(life, f"+$58 {lab.b(a + 0x58):02X}", end="; ")
    print("cleared", lab.b(0x8823), flush=True)
    return lab


if __name__ == "__main__":
    which = sys.argv[1] if sys.argv[1:] else "uej"
    limit = int(sys.argv[2]) if sys.argv[2:] else 200000
    stages = [int(c) for c in which if c.isdigit()] or range(8)
    seen = collections.defaultdict(lambda: [0, 0, 0])
    for g in [c for c in which if c.isalpha()]:
        for stage in stages:
            play(g, stage, limit, seen)
    for (kind, state), n in sorted(seen.items()):
        print(f"kind {kind:02X} state {state:02X}", *n)
