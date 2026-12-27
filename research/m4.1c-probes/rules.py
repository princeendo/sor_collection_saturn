"""Tests what the record of M4.1c reads in the code against what the routes do.

rules.py [NAME...] replays the routes in the probes' library with breakpoints and
watches, and compares: which entries of a wave are skipped; +$DF and the life of each
enemy; the pillar and the timer of 5.0, its lift and its choice of the last stage; the
countdown of 6.4. Exit 1 when something differs.
rules.py calls: the same rules where no route goes, by calls of the game's routines with
made-up entries and by pokes; and the line that closes floor 1 of 5.0.
plant.py shows that a wrong rule is caught.
"""

from __future__ import annotations

import ctypes
import itertools
import sys
from collections import Counter
from collections.abc import Iterable

from reached import BY_REGION
from replay import ROUTES, header
from whole import P1, P2, PLAY, Bot, mask, unpack

PILLAR = {2: 0x70, 4: 0x60, 6: 0x50, 8: 0x40}  # by the option $FFFF08, BCD
TIMER = {2: 0xE00, 4: 0xC00, 6: 0xA00, 8: 0x800}
# An entry's test begins, has the players less one in D0, goes on, is skipped; the
# players less one in D1 (usual, special); +$DF in D0; the life in D0 (and D0 or D3
# before it: the bars); the end; a blow at a button of the lift (the object in A0);
# the choice of stage 6, of stage 7; the timer falls; the calls of the
# frame wait at a section's end, one that runs ten times and one more.
WEST = {
    0x049042: "test",
    0x04905C: "players",
    0x049076: "go",
    0x0491CC: "skip",
    0x049446: "count",
    0x0494DC: "count",
    0x04945C: "+$DF",
    0x0494CE: "+$DF",
    0x049492: "bars",
    0x0494AE: "life",
    0x049512: "special",
    0x049536: "end",
    0x03EA68: "lift down",
    0x03EABC: "lift up",
    0x034170: "stage 6",
    0x034216: "stage 7",
    0x03EC88: "tick",
    0x032C50: "wait",
    0x032C62: "wait",
}
JAPAN = {
    0x0499F4: "test",
    0x049A0E: "players",
    0x049A28: "go",
    0x049B7E: "skip",
    0x049E0E: "+$DF",
    0x049E56: "+$DF",
    0x049E2A: "life",
    0x049E80: "life",
    0x049EA6: "end",
    0x03FCB8: "lift down",
    0x03FD0C: "lift up",
    0x035430: "stage 6",
    0x0354D6: "stage 7",
    0x03FED8: "tick",
    0x033F06: "wait",
    0x033F18: "wait",
}
WATCH = (0x88E2, 0x8894, 0x8814, 0x88F2, 0x886D, 0x88E0, 0x88E1, 0x881A)


def skipped(entry: bytes, level: int, two: bool) -> bool:
    return entry[7] * 2 > level or (not two and bool(entry[8] & 1))


def enemy(
    entry: bytes, level: int, two: bool, japan: bool, stage: int, table: bytes
) -> tuple[int, int]:
    """+$DF and the life, bars included, that an entry gives its enemy."""
    step, low, life = level // 2 - 2, entry[9] & 15, entry[18] * 52 + entry[19]
    if japan:
        more = step if entry[5] == 0x1B else 4 * step
        return max(0, low + step), entry[18] * 52 + max(4, entry[19] + more)
    if entry[24] & 0x40:
        kind = entry[5] - 0x1B
        row = (12 if kind == 6 and stage == 7 else kind) * 10 + level
        return max(0, low + step), table[row] + 52 * two + 52 * table[row + 1]
    step += two
    life += min(3, max(0, step)) * (life // 2)
    bars, rest = divmod(life, 52)
    # DIVU #4 at $049498 has the bars in the high word: from 4 on it overflows
    rest = (rest + 1) * 4 if bars > 3 else (rest + 3) // 4 * 4
    return max(0, low + step), bars * 52 + rest


def bcd(value: int) -> int:
    return (value >> 4) * 10 + (value & 15)


Hit = tuple[int, int, list[int], list[int], int]
Event = tuple[int, int, int, int, int]


class Check:
    def __init__(self, name: str) -> None:
        text = (ROUTES / f"{name}.txt").read_text()
        options, _, _ = header(text)
        six, hold = "--six-button" in options, "--hold-life" in options
        self.bot = Bot(BY_REGION[options[-1]], six, hold, False, 1)
        self.body = " ".join(x for x in text.splitlines() if not x.startswith("#"))
        self.japan = options[-1] == "ntsc-j"
        self.names = JAPAN if self.japan else WEST
        self.ram, self.frame = self.bot.ram, 0
        self.count = Counter[str]()
        self.bad: list[str] = []
        self.notes: list[str] = []
        self.entry, self.two, self.df, self.bars, self.life = 0, False, 0, 0, 0
        self.moving = False  # play in 5.0 already in the frame before
        self.fell, self.falls, self.lift = 0, 0, 0
        self.talk, self.began, self.choice = -1, 0, 0
        self.ticks, self.waits, self.left, self.talking = 0, 0, 0, False
        self.ran, self.fallen = 0, 0  # frames of a stretch, and the timer's ticks in it
        self.place, self.mode, self.late, self.chosen = (0, 0), 0, False, False

    def tally(self, what: str, good: bool, detail: object = "") -> None:
        self.count[what] += 1
        if not good:
            self.bad.append(f"{what} at frame {self.frame}: {detail}")

    def hit(self, name: str, d: list[int], a: list[int]) -> None:
        ram, rom = self.ram, self.bot.lab.rom
        level, d0 = ram.h(0xFB14), d[0]
        if name == "test":
            self.entry = a[1] & 0xFFFFFF
        elif name == "players":
            self.two = d0 & 0xFFFF == 1
        elif name in ("go", "skip") and self.entry:
            entry = rom[self.entry : self.entry + 26]
            want = skipped(entry, level, self.two)
            alone = " by one player" if not self.two and entry[8] & 1 else ""
            self.tally(f"entry: {name}{alone}", want == (name == "skip"), entry.hex())
            self.entry = 0
        elif name == "count":
            self.two = d[1] & 0xFF == 1
        elif name == "+$DF":
            self.df = d0 & 0xFF
        elif name == "bars":
            self.bars = d0 & 0xFFFF
        elif name in ("life", "special"):
            self.life = d0 & 0xFF
            if name == "special":
                self.bars = d[3] & 0xFF
        elif name == "end":
            at = a[1] & 0xFFFFFF
            entry = rom[at : at + 26]
            stage, table = ram.h(0xFB04), rom[0x49538:0x49600]
            df, life = enemy(entry, level, self.two, self.japan, stage, table)
            special = entry[5] == 0x1B if self.japan else bool(entry[24] & 0x40)
            bars = entry[18] if self.japan else self.bars
            what = "special" if special else "usual"
            what += f" enemy, level {level}, {1 + self.two} pl."
            got = self.df, self.life + 52 * bars
            self.tally(what, got == (df, life), (entry.hex(), got, df, life))
            if ram.life(a[2] & 0xFFFF) != life:
                self.count[f"entry kind {entry[5]:X} sets its own life"] += 1
            if ram.b((a[2] & 0xFFFF) + 0xDF) != df:
                self.count[f"entry kind {entry[5]:X} sets its own +$DF"] += 1
        elif name.startswith("lift"):
            self.lift = 1 if name == "lift up" else -1
            button = a[0] & 0xFFFF
            place = ram.h(button + 0x40), ram.h(button + 0x44)
            good = place == ((60, 176) if name == "lift up" else (20, 216))
            self.tally(name, good and ram.b(0x881A) == 4)
        elif name == "tick":
            self.ticks += 1
            good = ram.place() == (5, 0) and ram.h(0xFB00) == PLAY
            good &= ram.b(0x881A) == 4 and not self.talking and not self.waits
            self.tally("tick of the timer", good, ram.place())
        elif name == "wait":
            self.waits += 1
        elif name.startswith("stage"):
            self.choice = int(name[-1])
            left = ram.h(0x88EA)
            good = (left > 0) == (self.choice == 6) and left == self.talk
            good &= ram.h(0x884A) == (3 if left else 4)
            good &= ram.b(0x88F1) == (left > 0)
            self.tally("choice of the last stage", good, left)
            self.notes.append(f"{left} left (talk: {self.talk}), {name}")

    def event(self, at: int, old: int, new: int) -> None:
        ram, place = self.ram, self.ram.place()
        option = ram.h(0xFF08)
        if at == 0x88E2 and new and old == 0:
            self.tally("start of the pillar", new == PILLAR[option], new)
            self.tally("start of the timer", ram.h(0x88EA) == TIMER[option])
        elif at == 0x88E2 and place == (5, 0):
            self.fell = self.fell or self.frame
            # a tick may end just after the frame that began it
            late = self.frame - self.fell - 180 * self.falls
            good = bcd(old) - bcd(new) == 1 and abs(late) <= 1
            self.tally("fall of the pillar", good, late)
            self.falls += 1
        elif at in (0x88E0, 0x88E1) and new:
            whole = ram.h(0x88E4 if at == 0x88E0 else 0x88E6)
            self.tally("machine broken", place == (5, 5) and whole == 0, whole)
            door = 2 if at == 0x88E0 else 5
            self.tally("its door", ram.b(0x88E3) == door)
        elif at == 0x881A and (old, new) == (3, 4):
            self.tally("end of the pillar", ram.b(0x88E2) == 0)
        elif at == 0x886D and new == 4 and place == (5, 0):
            self.talk = ram.h(0x88EA)
            both = ram.b(0x88E0) and ram.b(0x88E1) and ram.b(0x8894) == 1
            here = 0x500 <= ram.h(0x8880) <= 0x508
            self.tally("start of the talk", bool(both) and here, ram.h(0x8880))
        elif at == 0x8894 and self.moving and abs(new - old) == 1:
            self.tally("floor of the lift", new - old == self.lift, (old, new))
        elif at == 0x8814 and place == (6, 4):
            if new == 3:
                self.tally("start of the countdown", ram.h(0x8850) == 0)
            elif old == 3:
                self.began = self.frame
        elif at == 0x88F2 and new and place == (6, 4):
            self.tally("end of the countdown", ram.h(0x8850) == 0)
            took = self.frame - self.began
            self.tally("length of the countdown", abs(took - 9000) <= 1, took)

    def after(self, hits: list[Hit], events: list[Event]) -> None:
        """One frame has run, with these breakpoints and changes."""
        ram = self.ram
        self.frame += 1
        self.ticks = 0
        for _, pc, d, a, _ in hits:
            self.hit(self.names[pc], d, a)
        for _, _, at, old, new in events:
            self.event(at, old, new)
        place, mode, left = ram.place(), ram.h(0xFB00), ram.h(0x88EA)
        play = place == (5, 0) and mode == PLAY
        if mode == self.mode == PLAY and place == self.place:
            fell = self.left - left
            self.tally("fall of the timer", fell == self.ticks, (fell, self.ticks))
        self.talking = ram.h(0x886C) != 0
        going = play and ram.b(0x881A) == 4 and left > 0
        if going and not self.talking and not self.waits:
            self.ran, self.fallen = self.ran + 1, self.fallen + self.ticks
            # it begins one frame late, and a tick can end just after its frame
            good = abs(self.ran - self.fallen) <= 2
            self.tally("one tick a frame", good, (self.ran, self.fallen))
        else:
            self.ran = self.fallen = 0
        if self.mode == PLAY != mode:
            if self.waits:
                self.tally("wait at the end of a section", self.waits == 11, self.waits)
            self.waits = 0
        if self.place == (5, 0) != place and self.talk >= 0:
            self.tally("section after the talk", place == (5, 7), place)
        self.moving, self.left, self.place, self.mode = play, left, place, mode
        self.late |= ram.b(0x88F2) != 0
        if self.choice and place[0] > 5 and not self.chosen:
            self.tally("stage after 5.7", place[0] == self.choice)
            self.chosen = True
        if mode in (0x3C, 0x3E) and self.choice:
            self.tally("ending of stage 6", self.late == (mode == 0x3C), self.late)
            self.choice = 0


def only(bot: Bot, breakpoints: Iterable[int]) -> None:
    """These breakpoints, and none that the library still has from before."""
    for at in {**WEST, **JAPAN}:
        bot.lib.lab_brk()[at] = 0
    bot.lab.brk(*breakpoints)
    bot.lib.lab_clr()


def replay(checks: list[Check]) -> None:
    """The route, once, for all the checks; they share the first one's machine."""
    bot, names = checks[0].bot, checks[0].names
    only(bot, names)
    bot.lab.watch(*WATCH)
    hits, events = ctypes.c_uint32(), ctypes.c_uint32()
    for one, two in unpack(checks[0].body):
        bot.step(one, two)
        bot.lib.lab_hit(ctypes.byref(hits))
        bot.lib.lab_ev(ctypes.byref(events))
        seen = bot.lab.hits() if hits.value else []
        changed = bot.lab.ev() if events.value else []
        for check in checks:
            check.after(seen, changed)
        if seen or changed:
            bot.lib.lab_clr()


def line() -> int:
    """Both players go right on floor 1 with door 2's machine whole; the number of times
    that the code closed the way at another place than 1,056 + the depth."""
    check, wrong = Check("us-2p"), 0
    bot, ram = check.bot, check.ram
    for one, two in list(unpack(check.body))[:268539]:
        bot.step(one, two)
    only(bot, [0x002F88])
    closed = 0
    for t in range(1300):
        # jump, hit what stands in the way, and keep to the back
        pad = mask("R" + "C" * (t % 40 < 4) + "U" * (t % 60 < 8))
        pad |= mask("B") * (200 < t < 900 and t % 12 < 4)
        bot.step(pad, pad)
        for _, _, d, a, _ in bot.lab.hits():
            x, y = d[0] & 0xFFFF, ram.s((a[0] & 0xFFFF) + 0x44)
            wrong += not (x - 48 <= 1056 + y < x and ram.b(0x88E0) == 0)
            closed += 1
            print(f"closed at place {x}, depth {y}")
        bot.lib.lab_clr()
    return wrong + (closed == 0)


# Where the routines are: the enemy of an entry (usual, special, which Japan tells apart
# in one), the test of an entry, the start of the pillar, the line of floor 1.
ROUTINES = {
    "u": (0x04942C, 0x049034, 0x04872C, 0x002F40),
    "e": (0x04942C, 0x049034, 0x04872C, 0x002F40),
    "j": (0x049DDE, 0x0499E6, 0x0490DC, 0x003E86),
}
ENTRY, SLOT = 0x9000, 0xE100  # in work RAM; the routines take any address


def called(route: str) -> int:
    check = Check(route)
    bot, ram, japan = check.bot, check.ram, check.japan
    lab = bot.lab
    enemies, tests, start, closed = ROUTINES[lab.g]
    for one, two in list(unpack(check.body))[:900]:
        bot.step(one, two)
    ready = lab.save()
    rng = bot.rng

    def call(at: int, d: tuple[int, int] = (0, 0), a: tuple[int, ...] = (0,)) -> bool:
        longs = ctypes.c_uint32 * 8
        bases = [0xFF0000 | x for x in a] + [0] * (8 - len(a))
        return bool(lab.l.lab_call(at, longs(*d), longs(*bases), longs()))

    def word(at: int, value: int) -> None:
        lab.poke(at, value >> 8 & 255, value & 255)

    bad = Counter[str]()
    for n in range(20000):
        entry = bytearray(rng.randrange(256) for _ in range(26))
        entry[18], entry[19] = rng.randrange(7), rng.randrange(1, 200)
        entry[24] &= 0xBF
        if rng.random() < 0.3:  # special: of the kinds that the table has
            entry[5], entry[24] = 0x1B + rng.randrange(7), entry[24] | 0x40
        level, two = rng.choice((2, 4, 6, 8) if japan else (4, 6, 8)), n % 2 == 1
        stage = rng.randrange(8)
        lab.poke(ENTRY, *entry)
        lab.poke(SLOT, *bytes(0x100))
        word(0xFB14, level)
        word(0xFB04, stage)
        word(P1, 2)
        word(P2, 2 if two else 0)
        back = call(enemies, a=(0, ENTRY, SLOT))
        table = lab.rom[0x49538:0x49600]
        want = enemy(bytes(entry), level, two, japan, stage, table)
        got = ram.b(SLOT + 0xDF), ram.life(SLOT)
        bad["enemy"] += not back or got != want
        if got != want and bad["enemy"] < 4:
            print("  !", entry.hex(), level, two, stage, "is", got, "not", want)
    only(bot, [at for at, name in check.names.items() if name in ("go", "skip")])
    for seven, eight, level, two in itertools.product(
        range(8), range(4), (2, 4, 6, 8), (False, True)
    ):
        lab.load(ready)
        entry = bytearray(26)
        entry[7], entry[8] = seven, eight
        lab.poke(ENTRY, *entry)
        word(0xFB14, level)
        word(0xF55E, 0)
        word(P1, 2)
        word(P2, 2 if two else 0)
        bot.lib.lab_clr()
        call(tests, a=(0, ENTRY, SLOT))
        first = check.names[lab.hits()[0][1]]
        bad["skip"] += (first == "skip") != skipped(bytes(entry), level, two)
    for option in PILLAR:
        lab.load(ready)
        word(0xFF08, option)
        call(start)
        begun = ram.b(0x88E2), ram.h(0x88EA)
        bad["pillar"] += begun != (PILLAR[option], TIMER[option])
    for past, broken in itertools.product((0, 1, 2, 47, 48, 49), (0, 1)):
        states = (0, 0x80), (0, 0), (1, 0x80)  # +$5C, +$58
        for y, (held, flags) in itertools.product((160, 172, 205), states):
            lab.load(ready)
            lab.poke(0xFB02, 0, 0, 0, 5)
            lab.poke(0x88E0, broken)
            lab.poke(0x8894, 1)
            word(P1, 2)
            word(P1 + 0x5C, held)
            lab.poke(P1 + 0x58, flags)
            call(closed, (1056 + y + past, y), (P1,))
            thrown = bool(ram.b(P1 + 0x58) & 4)
            free = flags & 0x80 and not held
            bad["line"] += thrown != bool(1 <= past <= 48 and not broken and free)
    print(route[:2], "calls that differ:", dict(bad))
    return bad.total()


def calls() -> int:
    return sum(called(x) for x in ("us-battle", "eu-attract", "jp-battle")) + talks()


def talks() -> int:
    """Near the right end of floor 1, with the scroll and the machines' flags set by
    hand before each frame: is there a talk?"""
    wrong = 0
    for route in ("eu-late", "jp-1p-sammy"):
        check = Check(route)
        bot, ram = check.bot, check.ram
        for one, two in unpack(check.body):
            bot.step(one, two)
            flags = ram.b(0x88E0) and ram.b(0x88E1)
            if flags and ram.place() == (5, 0) and ram.h(0x8880) >= 0x4E0:
                break
        ready = bot.lab.save()
        for scroll in (0x4FF, 0x500):  # the camera drifts, so nothing beyond $508
            for flags in itertools.product((0, 1), (0, 1)):
                bot.lab.load(ready)
                began = False
                for _ in range(5):
                    bot.lab.poke(0x88E0, *flags)
                    bot.lab.poke(0x8880, scroll >> 8, scroll & 255)
                    bot.step(0)
                    began |= ram.h(0x886C) != 0
                right = began == (scroll >= 0x500 and flags == (1, 1))
                wrong += not right
                if began or not right:
                    print(f"{route}: scroll {scroll:X}, flags {flags}: talk {began}")
    return wrong


def main() -> None:
    if sys.argv[1:] == ["calls"]:
        sys.exit(calls() + line() > 0)
    wrong = 0
    for name in sys.argv[1:] or sorted(p.stem for p in ROUTES.glob("*.txt")):
        check = Check(name)
        replay([check])
        wrong += len(check.bad)
        print(f"{name}: {len(check.bad)} differ", *check.bad[:5], sep="\n  ! ")
        for what, n in sorted(check.count.items()):
            print(f"  {n:6,} {what}")
        for note in check.notes:
            print("  ", note)
        sys.stdout.flush()
    sys.exit(wrong > 0)


if __name__ == "__main__":
    main()
