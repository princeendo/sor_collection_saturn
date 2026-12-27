"""Shows that rules.py catches a wrong reading: each plant below puts one into it.

plant.py [NAME...] replays the routes once with all the wrong versions side by side,
then runs those with a "calls" test, and says for each what caught it. Exit 1 when one
was not caught.
"""

from __future__ import annotations

import contextlib
import io
import sys
import types
from pathlib import Path

import rules

TEXT = Path(rules.__file__).read_text()
ROUTES = ("us-1p-axel", "us-1p-roo", "us-2p", "jp-1p-sammy", "jp-1p-roo", "jp-2p")
# What the wrong version says: the text of rules.py, and what stands there instead.
PLANTS = {
    "skip: bit 0 clear": ("bool(entry[8] & 1)", "not entry[8] & 1"),
    "skip: bit 1": ("bool(entry[8] & 1)", "bool(entry[8] & 2)"),
    "skip: two players too": ("(not two and bool(entry[8] & 1))", "bool(entry[8] & 1)"),
    "skip: at the level": ("entry[7] * 2 > level", "entry[7] * 2 >= level"),
    "+$DF: five bits": ("entry[9] & 15", "entry[9] & 31"),
    "+$DF: L one more": ("level // 2 - 2", "level // 2 - 1"),
    "+$DF: may be below 0": (
        "        return max(0, low + step), entry[18]",
        "        return low + step & 255, entry[18]",
    ),
    "+$DF: a second player adds in Japan": (
        "        return max(0, low + step), entry[18]",
        "        return max(0, low + step + two), entry[18]",
    ),
    "+$DF, life: he adds nothing in the USA": ("    step += two\n", ""),
    "+$DF: he adds to special ones": (
        "return max(0, low + step), table",
        "return max(0, low + step + two), table",
    ),
    "life: a third a step": ("(life // 2)", "(life // 3)"),
    "life: two steps at most": ("min(3, max(0, step))", "min(2, max(0, step))"),
    "life: no overflow": ("if bars > 3 else", "if bars > 99 else"),
    "life: overflow from five bars": ("if bars > 3 else", "if bars > 4 else"),
    "life: not rounded": ("(rest + 3) // 4 * 4", "rest"),
    "life: Japan without its bars": ("entry[18] * 52 + max(4", "max(4"),
    "life: Japan down to 0": ("max(4, entry[19]", "max(0, entry[19]"),
    "life: Japan 3 a step": ("else 4 * step", "else 3 * step"),
    "life: Japan's special 4 a step": ("more = step if", "more = 4 * step if"),
    "life: special, one table row": ("(12 if kind == 6", "(6 if kind == 6"),
    "life: special, no second player": ("table[row] + 52 * two", "table[row]"),
    "life: special as usual ones": ("if entry[24] & 0x40:", "if False:"),
    "pillar, option 2": ("2: 0x70", "2: 0x71"),
    "pillar, option 4": ("4: 0x60", "4: 0x61"),
    "pillar, option 6": ("6: 0x50", "6: 0x51"),
    "pillar, option 8": ("8: 0x40", "8: 0x41"),
    "timer, option 2": ("2: 0xE00", "2: 0xE01"),
    "timer, option 4": ("4: 0xC00", "4: 0xC01"),
    "timer, option 6": ("6: 0xA00", "6: 0xA01"),
    "timer, option 8": ("8: 0x800", "8: 0x801"),
    "pillar: 179 frames": ("180 * self.falls", "179 * self.falls"),
    "pillar: two at a time": ("bcd(old) - bcd(new) == 1", "bcd(old) - bcd(new) == 2"),
    "pillar: over at 1": ("ram.b(0x88E2) == 0)", "ram.b(0x88E2) == 1)"),
    "timer: runs before the pillar is over": (
        "going = play and ram.b(0x881A) == 4 and",
        "going = play and",
    ),
    "timer: runs in the rooms": (
        "going = play and ram.b(0x881A) == 4 and",
        "going = place[0] == 5 and mode == PLAY and",
    ),
    "timer: runs in the talk": (
        "not self.talking and not self.waits:",
        "not self.waits:",
    ),
    "timer: runs in the wait": (
        "not self.talking and not self.waits:",
        "not self.talking:",
    ),
    "timer: one in two frames": (
        "self.fallen + self.ticks\n",
        "self.fallen + 2 * self.ticks\n",
    ),
    "wait of ten frames": ("self.waits == 11", "self.waits == 10"),
    "lift: buttons the other way": (
        '(60, 176) if name == "lift up" else (20, 216)',
        '(20, 216) if name == "lift up" else (60, 176)',
    ),
    "lift: floors the other way": ("new - old == self.lift", "old - new == self.lift"),
    "lift: works before the pillar is over": (
        "good and ram.b(0x881A) == 4",
        "good and ram.b(0x881A) == 0",
    ),
    "machines: each other's flag": ("door = 2 if", "door = 5 if"),
    "machines: at 1": ("and whole == 0", "and whole == 1"),
    "talk: on floor 2": ("ram.b(0x8894) == 1", "ram.b(0x8894) == 2"),
    "talk: door 2's flag is enough": ("flags == (1, 1)", "flags[0] == 1"),
    "talk: door 5's flag is enough": ("flags == (1, 1)", "flags[1] == 1"),
    "talk: from scroll $4FF": ("scroll >= 0x500", "scroll >= 0x4FF"),
    "talk: then 5.6": ("place == (5, 7)", "place == (5, 6)"),
    "choice: stage 6 only above 64": (
        "(left > 0) == (self.choice",
        "(left > 64) == (self.choice",
    ),
    "choice: the other stage": ("== (self.choice == 6)", "== (self.choice == 7)"),
    "choice: $FF884A": ("(3 if left else 4)", "(4 if left else 3)"),
    "choice: $FF88F1": ("ram.b(0x88F1) == (left > 0)", "ram.b(0x88F1) == (left == 0)"),
    "choice: another stage follows": (
        "place[0] == self.choice",
        "place[0] != self.choice",
    ),
    "6.4: starts at 3:01": (
        '"start of the countdown", ram.h(0x8850) == 0',
        '"start of the countdown", ram.h(0x8850) == 1',
    ),
    "6.4: 8,998 frames": ("took - 9000", "took - 8998"),
    "6.4: late gives $3E": (
        "self.late == (mode == 0x3C)",
        "self.late == (mode == 0x3E)",
    ),
    "line: 47 wide": ("1 <= past <= 48", "1 <= past <= 47"),
    "line: 49 wide": ("1 <= past <= 48", "1 <= past <= 49"),
    "line: at 1,057": ("1 <= past <= 48", "2 <= past <= 49"),
    "line: whatever the flag": ("<= 48 and not broken", "<= 48"),
    "line: whatever +$5C": ("flags & 0x80 and not held", "flags & 0x80"),
    "line: whatever +$58": ("flags & 0x80 and not held", "not held"),
}
CALLS = ("skip", "+$DF", "life", "pillar, ", "timer, ", "line", "talk")


def planted(name: str) -> types.ModuleType:
    old, new = PLANTS[name]
    assert TEXT.count(old) == 1, (name, TEXT.count(old))
    module = types.ModuleType("planted")
    sys.modules["planted"] = module
    exec(compile(TEXT.replace(old, new), name, "exec"), module.__dict__)
    return module


def by_calls(module: types.ModuleType, name: str) -> int:
    with contextlib.redirect_stdout(io.StringIO()):
        if name.startswith("talk"):
            return int(module.talks())
        return int(module.called("us-battle") + module.called("jp-battle"))


def main() -> None:
    modules = {name: planted(name) for name in PLANTS}
    caught: dict[str, list[str]] = {name: [] for name in PLANTS}
    for route in sys.argv[1:] or ROUTES:
        right = rules.Check(route)
        checks = {}
        for name, module in modules.items():
            module.Bot = lambda *_, bot=right.bot: bot  # type: ignore[attr-defined]
            checks[name] = module.Check(route)
        rules.replay([right, *checks.values()])
        assert not right.bad, right.bad[:3]
        for name, check in checks.items():
            if check.bad:
                caught[name].append(f"{route} ({len(check.bad)})")
    # after the routes, as the wrong ones: the right version must pass
    assert by_calls(rules, "") == by_calls(rules, "talk") == 0
    for name, module in modules.items():
        if name.startswith(CALLS):
            module.Bot = rules.Bot  # type: ignore[attr-defined]
            n = by_calls(module, name)
            if n:
                caught[name].append(f"calls ({n})")
        print(f"{name}: {', '.join(caught[name]) or 'NOT CAUGHT'}", flush=True)
    sys.exit(not all(caught.values()))


if __name__ == "__main__":
    main()
