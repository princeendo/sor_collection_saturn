"""Tests what the record of M4.1c reads in the code against what the routes do.

rules.py [NAME...] replays the routes in the probes' library with breakpoints and
watches, and compares: which entries of a wave are skipped; +$DF and the life of each
enemy; the pillar and the timer of 5.0, its lift and its choice of the last stage; the
countdown of 6.4. Exit 1 when something differs.
rules.py line: where floor 1 of 5.0 stops the players while $FF88E0 is 0 (us-2p).
"""

from __future__ import annotations

import ctypes
import sys
from collections import Counter

from reached import BY_REGION
from replay import ROUTES, header
from whole import PLAY, Bot, mask, unpack

PILLAR = {2: 0x70, 4: 0x60, 6: 0x50, 8: 0x40}  # by the option $FFFF08, BCD
TIMER = {2: 0xE00, 4: 0xC00, 6: 0xA00, 8: 0x800}
# An entry's test begins, has the players less one in D0, goes on, is skipped; the
# players less one in D1 (usual, special); +$DF in D0; the life in D0 (and D0 or D3
# before it: the bars); the end; a blow at a button of the lift (the object in A0);
# the choice of stage 6, of stage 7.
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
}
WATCH = (0x88E2, 0x88EA, 0x88EB, 0x8894, 0x8814, 0x88F2, 0x886D, 0x88E0, 0x88E1)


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
            self.tally(name, place == ((60, 176) if name == "lift up" else (20, 216)))
        elif name.startswith("stage"):
            self.choice = int(name[-1])
            left = ram.h(0x88EA)
            self.tally("choice of the last stage", (left > 0) == (self.choice == 6))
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
        elif at == 0x88EB and old - new in (1, -255):
            good = place == (5, 0) and ram.b(0x881A) == 4
            self.tally("tick of the timer", good, place)
        elif at == 0x886D and new == 4 and place == (5, 0):
            self.talk = ram.h(0x88EA)
            both = ram.b(0x88E0) and ram.b(0x88E1) and ram.b(0x8894) == 1
            here = 0x500 <= ram.h(0x8880) <= 0x508
            self.tally("start of the talk", bool(both) and here, ram.h(0x8880))
        elif at == 0x8894 and self.moving and abs(new - old) == 1:
            self.tally("floor of the lift", new - old == self.lift, (old, new))
        elif at == 0x8814 and place == (6, 4):
            if new == 3:
                self.began = 0
            elif old == 3:
                self.began = self.frame
        elif at == 0x88F2 and new and place == (6, 4):
            self.tally("end of the countdown", ram.h(0x8850) == 0)
            self.notes.append(f"6.4: {self.frame - self.began} frames from 3:00 to 0")

    def run(self) -> None:
        lab, lib = self.bot.lab, self.bot.lib
        for at in {**WEST, **JAPAN}:  # the library keeps those of the last route
            lib.lab_brk()[at] = at in self.names
        lab.watch(*WATCH)
        hits, events = ctypes.c_uint32(), ctypes.c_uint32()
        late = chosen = False
        for one, two in unpack(self.body):
            self.bot.step(one, two)
            self.frame += 1
            lib.lab_hit(ctypes.byref(hits))
            lib.lab_ev(ctypes.byref(events))
            if hits.value:
                for _, pc, d, a, _ in lab.hits():
                    self.hit(self.names[pc], d, a)
            if events.value:
                for _, _, at, old, new in lab.ev():
                    self.event(at, old, new)
            if hits.value or events.value:
                lib.lab_clr()
            self.moving = self.ram.place() == (5, 0) and self.ram.h(0xFB00) == PLAY
            late |= self.ram.b(0x88F2) != 0
            if self.choice and self.ram.h(0xFB04) > 5 and not chosen:
                self.tally("stage after 5.7", self.ram.h(0xFB04) == self.choice)
                chosen = True
            if self.ram.h(0xFB00) in (0x3C, 0x3E) and self.choice:
                good = late == (self.ram.h(0xFB00) == 0x3C)
                self.tally("ending of stage 6", good, late)
                self.choice = 0


def line() -> int:
    """Both players go right on floor 1 with door 2's machine whole; the number of times
    that the code closed the way at another place than 1,056 + the depth."""
    check, wrong = Check("us-2p"), 0
    bot, ram = check.bot, check.ram
    for one, two in list(unpack(check.body))[:268539]:
        bot.step(one, two)
    bot.lab.brk(0x002F88)
    for t in range(1300):
        # jump, hit what stands in the way, and keep to the back
        pad = mask("R" + "C" * (t % 40 < 4) + "U" * (t % 60 < 8))
        pad |= mask("B") * (200 < t < 900 and t % 12 < 4)
        bot.step(pad, pad)
        for _, _, d, a, _ in bot.lab.hits():
            x, y = d[0] & 0xFFFF, ram.s((a[0] & 0xFFFF) + 0x44)
            wrong += not (x - 8 < 1056 + y < x and ram.b(0x88E0) == 0)
            print(f"closed at place {x}, depth {y}")
        bot.lib.lab_clr()
    return wrong


def main() -> None:
    if sys.argv[1:] == ["line"]:
        sys.exit(line() > 0)
    wrong = 0
    for name in sys.argv[1:] or sorted(p.stem for p in ROUTES.glob("*.txt")):
        check = Check(name)
        check.run()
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
