"""The routes of M4.1c: what each one chooses, the menus, and where the game waits."""

from __future__ import annotations

import itertools
import time
from pathlib import Path
from typing import TextIO

from short import SHORT
from whole import (
    DOORS,
    P1,
    P2,
    PLAY,
    SLOTS,
    WAYS,
    Bot,
    Goal,
    Route,
    machine,
    unpack,
    write,
)

# Pads from the menu on: Down for its cursor, Right for the character.
ONE = " 6:S 180:- "
TWO = " 6:D 20:- 6:S 180:- "
OPTIONS = " 4:D 20:- 4:D 20:- 6:S 120:- "
STAGES = " 4:D 20:- 4:D 20:- 4:D 20:- 10:UB 6:UBS 120:- " + "4:D 12:- " * 6
MENU = " 180:- 4:U 20:- 4:U 20:- "  # back from the options, to ONE PLAYER
AXEL, BLAZE, SKATE, ZAN, ROO = ("4:R 26:- " * n + "4:- " for n in range(5))
ZAN_BLAZE = "4:R 26:- 4:R 26:- "
# The doors of 5.0. A wall parts floor 2: 7 and 8 are reached by the lift at the right
# end, past the block on floor 1 that the machine behind door 2 opens. The countdown
# runs out.
EVERY = (1, 4, 6, 2, 3, 8, 7, 5)


def whole_games(g: str) -> dict[str, Route]:
    """One player in time, one player late, and two players at the hardest level."""
    # Two players at the hardest level meet the most enemies ($049050 to $049072).
    leave, right = ("4:S", 2) if g == "j" else ("4:B", 1)
    way = 4 if g == "u" else 2
    hardest = OPTIONS + "4:R 12:- " * right + leave + MENU
    return {
        "1p-axel": Route(
            g,
            f"Axel, way {way}, in time in 5.0 and 6.4",
            start=ONE + AXEL,
            way=way,
        ),
        "1p-roo": Route(
            g,
            "Roo, way 3, in time in 5.0, late in 6.4",
            start=ONE + ROO,
            roo=True,
            way=3,
            late=True,
        ),
        "2p": Route(
            g,
            "Zan and Blaze, hardest level, way 4, every door of 5.0, late, stage 7",
            start=hardest + TWO + ZAN_BLAZE,
            two=True,
            way=4,
            doors=EVERY,
        ),
    }


def easy(g: str, what: str, leave: str) -> Route:
    start = OPTIONS + f"4:L 12:- 4:{leave}" + MENU + ONE + SKATE
    return Route(g, what, start=start, six=True, way=1)


def hidden(g: str, what: str, walk: str, then: tuple[int, ...]) -> Route:
    """Lives by the pads alone: a hidden character after CONTINUE in 1.0."""
    held = tuple((0, 2 - i, c) for i, c in enumerate(reversed(walk)))
    return Route(g, what, ONE + AXEL, hold=False, walk=held, die=(1, 0), then=then)


ROUTES = {f"us-{k}": r for k, r in whole_games("u").items()}
ROUTES |= {f"jp-{k}": r for k, r in whole_games("j").items()}
ROUTES |= {f"eu-{k}": r for k, r in whole_games("e").items() if k != "1p-roo"}
ROUTES |= SHORT
ROUTES |= {
    "us-1p-skate": easy("u", "Skate, six buttons, EASY, way 1, the early end", "B"),
    "jp-1p-sammy": easy("j", "Sammy, six buttons, EASY, way 1, on to stage 6", "S"),
    "us-shiva": hidden("u", "Life not held: Axel, then Shiva", "B", (2,)),
    "jp-ash-shiva": hidden("j", "Life not held: Axel, Ash, Shiva", "AB", (0, 2)),
    "eu-late": Route(
        "e",
        "Blaze from 5.0 by the stage select, late in 6.4",
        start=STAGES + "4:R 12:- " * 5 + "4:B" + MENU + ONE + BLAZE,
        late=True,
    ),
}


def goals(bot: Bot, route: Route) -> tuple[Goal, Goal]:
    """Where the game waits for each player to go: place, depth and button."""
    ram, both = bot.ram, None
    if ram.place() == (4, 0) and ram.b(0x8823) and not ram.b(0xFB08):
        return (*WAYS[route.way], "B"), None
    if ram.place() == (2, 1) and ram.foes():  # lead the digger left, through the walls
        both = 8, ram.s(P1 + 0x44), "B"
    elif ram.place() == (5, 0):
        both = corridor(bot, route)
    elif ram.place() == (5, 5) and machine(ram):
        # Not one place alone: its corner stops who comes from below.
        both = bot.rng.choice(((250, 190, "B"), (200, 180, ""), (240, 176, "B")))
    return both, both


def corridor(bot: Bot, route: Route) -> Goal:
    """5.0: the lift at the left end, then the doors in the route's order."""
    ram = bot.ram
    left = [d for d in route.doors if d not in bot.doors]
    bot.door = left[0] if left else 9
    late = ram.h(0x88EA) == 0
    if ram.foes() and (late or not route.hold or ram.b(0x881A) != 4):
        return None
    if ram.b(0x881A) != 4:  # the lift does not work yet
        return 100, 200, ""
    x, floor = DOORS[left[0]] if left else (1450, 1)
    here, now = ram.b(0x8894), ram.s(P1 + 0x40)
    right = now > 1064 if here == 2 else bool(left) and left[0] > 6  # which lift
    if here != floor or (floor == 2 and right != (left[0] > 6)):
        side = "right" if right else "lift"
        near, far = (1948, 1988) if right else (100, 60)
        return (near, 178, side) if here < floor else (far, 214, side)
    there = abs(x - now) < 12
    return x, 166 if left and there else 190, "U" if left else "R"


def menus(bot: Bot, route: Route) -> None:
    """From power-on to the choice of the character."""
    ram = bot.ram
    if route.roo:
        while ram.h(0xFB00) != 0x0A:
            bot.press("6:S 60:-")
        bot.press("60:- 20:UB 6:UBS 120:-")
    while ram.h(0xFB00) != 0x1A:
        bot.press("6:S 114:-")
    bot.press("60:- " + route.start)
    bot.press("6:S/S 20:-" if route.two else "6:S 20:-")


def turn(bot: Bot, route: Route) -> None:
    """Play some frames on."""
    ram = bot.ram
    for stage, section, button in route.walk:
        if ram.place() == (stage, section) and ram.b(0x8823):
            bot.press(f"1:{button}")
            return
    if ram.place() == route.die and ram.h(P1 + 0x0C) not in route.then:
        if ram.foes():
            bot.press("30:-")
        else:
            bot.wander()
    elif route.late and ram.place() == (6, 4) and not ram.b(0x88F2):
        bot.wander()
    else:
        bot.decide(goals(bot, route))


def wait(bot: Bot, route: Route) -> None:
    """Not in play: scenes, talks, the initials, CONTINUE and the characters there."""
    ram = bot.ram
    if ram.h(0xFB00) == PLAY and ram.h(P1) == 0x5A and ram.h(P1 + 0x0C) != bot.next:
        bot.press("4:R 8:-")
    elif route.two:
        bot.press("4:C/C 26:-")
    else:
        bot.press("4:C 26:-")


def play(
    bot: Bot, route: Route, log: TextIO, until: int, path: Path | None = None
) -> None:
    """Play on to the ranking, or to frame UNTIL."""
    ram, begin = bot.ram, time.time()
    place, mode, count, who = None, 0, 0, 0
    then = list(route.then)
    if then:
        bot.next = then.pop(0)

    def note(*what: object) -> None:
        spent = int(time.time() - begin)
        print(len(bot.frames), f"{spent}s", *what, file=log, flush=True)

    while len(bot.frames) < until and not bot.fault:
        if ram.h(0xFB00) != mode:
            mode = ram.h(0xFB00)
            note(f"mode ${mode:02X} scene", ram.h(0x88EC))
        if mode in (0x34, 0x36) or (mode == 0 and place):
            break
        if mode != PLAY or not any(ram.playing(p) for p in (P1, P2)[: 1 + route.two]):
            wait(bot, route)
            continue
        if ram.place() != place:
            place = ram.place()
            if path:  # what there is so far
                write(bot, path, route.what)
            if place[0] == 5 and place[1]:
                bot.doors.add(ram.b(0x88E3))
            note("SECTION", *place, "door", ram.b(0x88E3), "timer", ram.h(0x88EA))
        now = ram.h(P1 + 0x0C) << 16 | ram.h(P1 + 0x8A) << 8 | ram.h(P1 + 0xA0)
        if now != who and ram.playing(P1):
            who = now
            note(
                "character, lives, continues", *(ram.h(P1 + a) for a in (12, 138, 160))
            )
            if ram.h(P1 + 0x0C) == bot.next and then:
                bot.next = then.pop(0)
        turn(bot, route)
        count += 1
        if count % 40 == 0:
            foes = (a for a in SLOTS if ram.h(a))
            kinds = (f"{ram.h(a + 12):X}/{ram.h(a):X}:{ram.life(a)}" for a in foes)
            where = (ram.s(P1 + 0x40), ram.s(P1 + 0x44), *ram.screen())
            note(*where, "cleared", ram.b(0x8823), "dull", bot.dull, *kinds)
    note("fault" if bot.fault else "end")


def run(route: Route, name: str, seed: int, out: Path, keep: int = 0) -> None:
    """Record a route; KEEP: go on from this frame (before 5.0) of the script there."""
    bot = Bot(route.cartridge, route.six, route.hold, route.two, seed)
    if route.play:
        route.play(bot)
    else:
        if keep:
            old = (out / f"{name}.txt").read_text().splitlines()
            frames = unpack(" ".join(x for x in old if not x.startswith("#")))
            for one, two in itertools.islice(frames, keep):
                bot.keep(one, two)
        else:
            menus(bot, route)
        bot.way = route.way
        with (out / f"{name}.log").open("w") as log:
            play(bot, route, log, route.frames, out / f"{name}.txt")
        bot.press("1200:-")  # the ranking, to the logo
    write(bot, out / f"{name}.txt", route.what)
