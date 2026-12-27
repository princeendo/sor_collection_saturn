"""Plays a whole game of SoR3 and records it as a pad script (M4.1c).

whole.py NAME [SEED [KEEP]] plays the route NAME of routes.py and writes $OUT/NAME.txt
and $OUT/NAME.log; KEEP goes on from that frame of the $OUT/NAME.txt already there.
$OUT/lab.dylib comes from research/m4.1a-probes/build.sh.

Every 30 frames it tries some plans (go there, hit, jump, throw, special ...) for 90
frames each from the same state, and keeps the one that scores best.
"""

from __future__ import annotations

import ctypes
import hashlib
import itertools
import os
import random
import sys
from collections.abc import Callable, Iterator
from dataclasses import dataclass
from pathlib import Path

sys.path.append(str(Path(__file__).resolve().parents[1] / "m4.1a-probes"))

SLOTS = range(0xE100, 0xE700, 0x100)
P1, P2 = 0xDF00, 0xE000
PLAY = 0x0E
LOOK, KEEP = 90, 30
BUTTONS = "UDLRABCSZYXM"  # bit 0 up, as md_bus.h
DOORS = {1: (592, 1), 2: (848, 1), 3: (1104, 1), 4: (528, 2), 5: (712, 2)}
DOORS |= {6: (968, 2), 7: (1224, 2), 8: (1488, 2), 9: (904, 0)}
WAYS = {1: (300, 160), 2: (384, 172), 3: (450, 215), 4: (312, 220)}


def mask(buttons: str) -> int:
    return sum(1 << BUTTONS.index(c) for c in set(buttons) if c != "-")


def spans(frames: list[tuple[int, int]]) -> Iterator[str]:
    """run_mdrt's script: TICKS:P1 or TICKS:P1/P2 for each run of equal pads."""
    names = [
        "".join(c for i, c in enumerate(BUTTONS) if m >> i & 1) or "-"
        for m in range(1 << 12)
    ]
    for (a, b), run in itertools.groupby(frames):
        both = names[a] + (f"/{names[b]}" if b else "")
        yield f"{sum(1 for _ in run)}:{both}"


def unpack(text: str) -> Iterator[tuple[int, int]]:
    """The pads of each frame of a script's spans."""
    for span in text.split():
        ticks, pads = span.split(":")
        one, _, two = pads.partition("/")
        yield from itertools.repeat((mask(one), mask(two or "-")), int(ticks))


class Ram:
    """Work RAM as the bot reads it."""

    def __init__(self, data: bytes | memoryview) -> None:
        self.m = data

    def b(self, a: int) -> int:
        return self.m[a]

    def h(self, a: int) -> int:
        return self.m[a] << 8 | self.m[a + 1]

    def s(self, a: int) -> int:
        v = self.m[a] << 8 | self.m[a + 1]
        return v - 0x10000 if v & 0x8000 else v

    def place(self) -> tuple[int, int]:
        return self.h(0xFB04), self.h(0xFB02)

    def foes(self) -> list[int]:
        """Slots that can be hit (m4.1a: a bot's rule)."""
        found = [a for a in SLOTS if self.h(a) not in (0, 8) and self.m[a + 0x58] >> 7]
        if self.place() == (6, 3) and self.h(0xEC00) and self.h(0xEC0C) == 0xF6:
            found.append(0xEC00)
        return found

    def life(self, a: int) -> int:
        return self.m[a + 0x6C] + 52 * self.h(a + 0x8A)

    def playing(self, p: int) -> bool:
        return 0 < self.h(p) < 0x5A

    def screen(self) -> tuple[int, int]:
        return self.s(0xF710), self.s(0xF718)


@dataclass(frozen=True)
class Route:
    cartridge: str
    what: str
    start: str = ""  # pads from the menu to the choice of the character
    roo: bool = False  # the title's code
    two: bool = False
    six: bool = False
    hold: bool = True
    way: int = 2  # through stage 4
    doors: tuple[int, ...] = (5, 2)
    late: bool = False  # let the time of 6.4 run out
    walk: tuple[tuple[int, int, str], ...] = ()  # button held at the end of a section
    die: tuple[int, int] | None = None  # lose there until a hidden character is taken
    then: tuple[int, ...] = ()  # characters to continue with
    frames: int = 400000
    play: Callable[[Bot], None] | None = None  # a short route's own pads


# A plan: (what, which target, a number from 0 to 7 that varies it)
Plan = tuple[str, int, int]
Goal = tuple[int, int, str] | None
FIGHT = ("combo", "combo", "special", "ahead", "dash", "jump", "throw", "knee")
SIX = ("why", "zed")
WALK = ("R", "L", "U", "D", "RU", "RD", "LU", "LD", "run", "roll", "wait", "hop")


def machine(ram: Ram) -> int:
    """What is left of the machine in the room of door 2 or 5; it must be broken."""
    return ram.h(0x88E4) if ram.b(0x88E3) == 2 else ram.h(0x88E6)


def toward(ram: Ram, p: int, x: int, y: int, near: int = 4) -> str:
    dx, dy = x - ram.s(p + 0x40), y - ram.s(p + 0x44)
    out = "R" * (dx > near) + "L" * (dx < -near)
    return out + "D" * (dy > near) + "U" * (dy < -near)


def fight(ram: Ram, p: int, a: int, what: str, n: int, t: int) -> str:
    """One frame's buttons to do WHAT to the object A."""
    dx = ram.s(a + 0x40) - ram.s(p + 0x40)
    dy = ram.s(a + 0x44) - ram.s(p + 0x44)
    to, away = ("R", "L") if dx > 0 else ("L", "R")
    state, tap = ram.h(p), t % 8 < 3
    if state in (0x16, 0x1A):  # it holds; C is the vault, never on kind $4A
        if what == "throw":
            return away + "B" * tap
        if what == "jump" and ram.h(a + 0x0C) != 0x4A:
            return "C" * tap
        return "B" * tap or "-"
    if state == 0x18:
        return to + "B" * (t % 16 < 3)
    up = "D" * (dy > 4) + "U" * (dy < -4)
    far = abs(dx)
    if what == "special" and far < 70 and abs(dy) < 20:
        return "A" * tap or "-"
    if what == "ahead" and far < 110 and abs(dy) < 14:
        return to + "A" * tap
    if what == "dash" and abs(dy) < 14 and far > 40:
        if ram.b(p + 0x0F) | 1 == 0x37 or t % 40 > 5:
            return to + "B" * (far < 80 and tap)
        return to if t % 40 < 2 else "-"
    if what == "jump" and 30 < far < 110 and abs(dy) < 14:
        return to + "C" * tap
    if what in ("throw", "knee"):
        return up + (to if far > 12 else "") or "-"
    reach = 44 + n
    if far > reach:
        return up + to
    if far < 14:
        return up + away
    if up:
        return up
    if (dx > 0) != bool(ram.b(p + 0x0F) & 1):
        return to
    return {"why": "Y", "zed": "Z"}.get(what, "B") * tap or "-"


def act(ram: Ram, p: int, plan: Plan, t: int, goal: Goal) -> str:
    what, which, n = plan
    if not ram.playing(p):
        return "C" if ram.h(p) >= 0x5A and t % 30 < 3 and what != "wait" else "-"
    if what == "goal" and goal:
        x, y, press = goal
        side = "R" if x > ram.s(p + 0x40) else "L"
        if abs(x - ram.s(p + 0x40)) > 40:  # a lane of its own, over or through crates
            if n in (4, 5):
                return side + "C" * (t % 40 < 4) + "B" * (16 <= t % 40 < 20)
            if ram.b(p + 0x0F) | 1 != 0x37 and 2 <= t % 30 < 5:
                return "-"  # the second press makes him run
            y = (y, 172, 205, 222)[n & 3]
            return toward(ram, p, x, y, 3) + "B" * (n > 5 and t % 12 < 3)
        go = toward(ram, p, x, y, 3)
        if press in ("lift", "right"):  # its buttons want a blow from their side
            press = "B" if ram.b(p + 0x0F) & 1 == (press == "right") else "RL"[press == "lift"]
            go = "" if len(go) < 2 and go in "LR" else go
        return go or press * (t % 8 < 3) or "-"
    if what in FIGHT or what in SIX:
        foes = ram.foes()
        if not foes:
            return "R" if n < 5 else "L"
        x, y = ram.s(p + 0x40), ram.s(p + 0x44)
        foes.sort(key=lambda a: abs(ram.s(a + 64) - x) + 2 * abs(ram.s(a + 68) - y))
        return fight(ram, p, foes[which % len(foes)], what, n, t)
    if what == "wait":
        return "-"
    side = "LR"[n & 1]
    if what == "run":
        return side if t % 60 < 2 or t % 60 > 5 else "-"
    if what == "roll":
        return "UD"[n >> 1 & 1] if t % 40 < 2 or 4 < t % 40 < 8 else "-"
    if what == "hop":
        return side + "C" * (t % 40 < 4) + "B" * (16 <= t % 40 < 20)
    return what + "B" * (n > 4 and t % 12 < 3)


class Bot:
    def __init__(self, cartridge: str, six: bool, hold: bool, two: bool, seed: int):
        from lab import Lab

        self.lab = Lab(cartridge, six=int(six))
        self.lib = self.lab.l
        if hold:
            self.lib.lab_hold(self.lab.buf, len(self.lab.rom))
        else:
            self.lib.lab_hold(None, 0)
        there = ctypes.addressof(self.lib.lab_w().contents)
        array = (ctypes.c_uint8 * 65536).from_address(there)
        self.ram = Ram(memoryview(array).cast("B"))
        self.hold, self.two, self.six = hold, two, six
        self.rng = random.Random(seed)
        self.frames: list[tuple[int, int]] = []
        self.state = ctypes.create_string_buffer(self.lib.lab_size())
        self.seen: set[tuple[int, int]] = set()
        self.at: tuple[int, int] | None = None
        self.last: list[tuple[int, int]] = []
        self.dull = 0
        self.doors: set[int] = set()  # of stage 5, that were taken
        self.door = 0  # the one to take next
        self.way = 0  # through stage 4
        self.next = 0xFF  # the character to continue with
        self.fault = False

    def step(self, a: int, b: int = 0) -> None:
        if self.lib.lab_run(1, a, b):
            self.fault = True

    def press(self, text: str) -> None:
        """Run spans of the script's form and record them."""
        for a, b in unpack(text):
            self.keep(a, b)

    def keep(self, a: int, b: int) -> None:
        self.step(a, b)
        self.frames.append((a, b))

    def look(
        self, plans: tuple[Plan, Plan] | None, goals: tuple[Goal, Goal]
    ) -> tuple[float, list[tuple[int, int]]]:
        """Try the plans (None: go on with the last pads) and say how good that was."""
        ram, rng = self.ram, self.rng
        place, cleared = ram.place(), ram.b(0x8823)
        whole = machine(ram) if place == (5, 5) else 0
        players = (P1, P2) if self.two else (P1,)
        lives = [ram.h(p + 0x8A) for p in players]
        start = [ram.b(p + 0x6C) for p in players]
        was = {a: (ram.h(a + 0x0C), ram.life(a)) for a in (*SLOTS, 0xEC00) if ram.h(a)}
        score, cells = 0.0, set[tuple[int, int]]()
        pads: list[tuple[int, int]] = []
        for t in range(LOOK):
            if plans is None:
                a, b = self.last[t] if t < len(self.last) else (0, 0)
            else:
                a = mask(act(ram, P1, plans[0], t, goals[0]))
                b = mask(act(ram, P2, plans[1], t, goals[1])) if self.two else 0
            self.step(a, b)
            if self.fault:
                self.fault = False
                return -1e9, pads
            pads.append((a, b))
            if ram.h(0xFB00) != PLAY:
                break
            for s in (*SLOTS, 0xEC00):
                if ram.h(s):
                    kind, life = ram.h(s + 0x0C), ram.life(s)
                    old = was.get(s)
                    if old and old[0] == kind and life < old[1]:
                        score += 10 * min(old[1] - life, 60)
                    was[s] = kind, life
                elif s in was:
                    del was[s]
                    score += 150
            if t % 8 == 7:
                x, y = ram.screen()
                cells.add((x >> 4, y >> 4))
        mode = ram.h(0xFB00)
        if mode in (0x20, 0x22, 0x0C, 0x24, 0x2C) or ram.place() != place:
            wrong = place == (5, 0) and ram.b(0x88E3) != self.door
            wrong |= place == (4, 0) and ram.b(0xFB08) != self.way
            score += -20000 if wrong else 20000
        elif place == (4, 0) and ram.b(0xFB08) not in (0, self.way):
            score -= 20000
        elif mode == 0x34:
            score -= 90000
        elif not cleared and ram.b(0x8823):
            score += 5000
        if whole:
            score += 10 * (whole - machine(ram))
        score += 40 * len(cells - self.seen)
        for p, n, life, goal in zip(players, lives, start, goals, strict=False):
            if ram.h(p + 0x8A) != n and mode == PLAY:
                score -= 8000
            if not self.hold and mode == PLAY:
                score -= 12 * max(0, life - ram.b(p + 0x6C))
            if goal and ram.playing(p):
                score -= abs(goal[0] - ram.s(p + 64)) + abs(goal[1] - ram.s(p + 68))
        foes = ram.foes()
        if foes and not any(goals):
            for p in players:
                x, y = ram.s(p + 0x40), ram.s(p + 0x44)
                score -= 0.4 * min(
                    abs(ram.s(a + 64) - x) + abs(ram.s(a + 68) - y) for a in foes
                )
        return score + rng.random(), pads

    def pick(self, goal: Goal) -> Plan:
        rng = self.rng
        if goal and rng.random() < 0.5:
            return "goal", 0, rng.choice((0, 0, 1, 2, 3, 4, 6, 7))
        moves = FIGHT + SIX * self.six if self.ram.foes() else WALK
        if self.dull > 6 and rng.random() < 0.5:
            moves = WALK
        return rng.choice(moves), rng.choice((0, 0, 1, 2)), rng.randrange(8)

    def decide(self, goals: tuple[Goal, Goal], tries: int = 10) -> None:
        """Play the next KEEP frames."""
        if self.ram.place() != self.at:
            self.at, self.last, self.dull = self.ram.place(), [], 0
            self.seen = set()
        self.lib.lab_save(self.state)
        found = []
        for i in range(tries):
            plans = (
                (self.pick(goals[0]), self.pick(goals[1]))
                if i or not self.last
                else None
            )
            found.append((*self.look(plans, goals), plans))
            self.lib.lab_load(self.state)
        found.sort(key=lambda f: -f[0])
        self.dull = 0 if found[0][0] > 60 else self.dull + 1
        if self.dull > 12 and not any(
            goals
        ):  # nothing helps: something long, by chance
            found = found[: 1 + len(found) // 2]
            self.rng.shuffle(found)
        pads, cleared = found[0][1], self.ram.b(0x8823)
        for a, b in pads[:KEEP]:
            self.keep(a, b)
            if self.ram.h(0xFB00) != PLAY or self.ram.b(0x8823) != cleared:
                break
        self.last = pads[KEEP:]
        x, y = self.ram.screen()
        self.seen.add((x >> 4, y >> 4))
        self.seen.add((x + 8 >> 4, y >> 4))

    def wander(self) -> None:
        """Move about without a fight."""
        plan = self.rng.choice(WALK), 0, self.rng.randrange(5)
        for t in range(KEEP):
            self.keep(mask(act(self.ram, P1, plan, t, None)), 0)


REGIONS = {"u": "ntsc-u", "j": "ntsc-j", "e": "pal"}


def write(bot: Bot, path: Path, what: str) -> None:
    """The script, headed by what replay.py needs: run_mdrt's options and the end."""
    options = " --hold-life" * bot.hold + " --six-button" * bot.six
    ram = hashlib.sha256(bot.ram.m).hexdigest()[:8]
    head = f"""# {what}
# options: --lag-free --timing exact{options} {REGIONS[bot.lab.g]}
# end: {len(bot.frames)} frames, work RAM {ram}
"""
    path.write_text(head + " ".join(spans(bot.frames)) + "\n")


def main() -> None:
    from routes import ROUTES, run

    name = sys.argv[1]
    seed = int(sys.argv[2]) if sys.argv[2:] else 1
    keep = int(sys.argv[3]) if sys.argv[3:] else 0
    run(ROUTES[name], name, seed, Path(os.environ["OUT"]), keep)


if __name__ == "__main__":
    main()
