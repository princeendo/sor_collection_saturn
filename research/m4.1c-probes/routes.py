"""The routes of M4.1c: what each one chooses, and the way through the menus."""

from __future__ import annotations

import time
from dataclasses import dataclass
from pathlib import Path
from typing import TextIO

from whole import DOORS, P1, P2, PLAY, SLOTS, WAYS, Bot, machine, write


@dataclass(frozen=True)
class Route:
    cartridge: str
    what: str
    two: bool = False
    six: bool = False
    hold: bool = True
    select: str = "2:-"  # pads on the select screen
    way: int = 2  # through stage 4
    doors: tuple[int, ...] = (5, 2)
    slow: bool = False  # let the countdown run out
    frames: int = 400000
    stage: int = 0  # by the stage select of the options
    tries: int = 10


ROUTES = {
    "test": Route("u", "test", frames=60000),
}


def goal(bot: Bot, route: Route) -> tuple[int, int, str] | None:
    """Where the game waits for the player to go: place, depth and button."""
    ram = bot.ram
    if ram.place() == (4, 0) and ram.b(0x8823):
        return (*WAYS[route.way], "B")
    if ram.place() == (5, 0):
        return corridor(bot, route)
    if ram.place() == (5, 5) and machine(ram):
        return 250, 190, "B"
    return None


def corridor(bot: Bot, route: Route) -> tuple[int, int, str] | None:
    """5.0: the lift at the left end, then the doors in the route's order."""
    ram = bot.ram
    left = [d for d in route.doors if d not in bot.doors]
    bot.door = left[0] if left else 9
    if ram.foes():
        return None
    if ram.b(0x881A) != 4:  # the lift does not work yet
        return 100, 200, ""
    x, floor = DOORS[left[0]] if left else (1450, 1)
    if ram.b(0x8894) != floor:
        return (100, 178, "lift") if ram.b(0x8894) < floor else (60, 214, "lift")
    there = abs(x - ram.s(P1 + 0x40)) < 12
    return x, 166 if left and there else 190, "U" if left else "R"


def menus(bot: Bot, route: Route) -> None:
    """From power-on to the start of play."""
    while bot.ram.h(0xFB00) != 0x1A:
        bot.press("6:S 114:-")
    bot.press("60:-")
    if route.two:
        bot.press("6:D 20:-")
    bot.press("6:S 180:-")
    bot.press(route.select)
    bot.press("6:S/S 20:-" if route.two else "6:S 20:-")


def play(bot: Bot, route: Route, log: TextIO, until: int) -> None:
    """Play on to the ranking, or to frame UNTIL."""
    ram, begin = bot.ram, time.time()
    place, mode, count = None, 0, 0

    def note(*what: object) -> None:
        spent = int(time.time() - begin)
        print(len(bot.frames), f"{spent}s", *what, file=log, flush=True)

    while len(bot.frames) < until and not bot.fault:
        if ram.h(0xFB00) != mode:
            mode = ram.h(0xFB00)
            note(f"mode ${mode:02X} scene", ram.h(0x88EC))
        if mode in (0x34, 0x36) or (mode == 0 and place):
            break
        if mode == PLAY and any(ram.playing(p) for p in (P1, P2)[: 1 + route.two]):
            if ram.place() != place:
                place = ram.place()
                if place[0] == 5 and place[1]:
                    bot.doors.add(ram.b(0x88E3))
                note("SECTION", *place, "door", ram.b(0x88E3), "timer", ram.h(0x88EA))
            bot.decide(goal(bot, route), route.tries)
            count += 1
            if count % 40 == 0:
                foes = (a for a in SLOTS if ram.h(a))
                kinds = (f"{ram.h(a + 12):X}/{ram.h(a):X}:{ram.life(a)}" for a in foes)
                where = (ram.s(P1 + 0x40), ram.s(P1 + 0x44), *ram.screen())
                note(*where, "cleared", ram.b(0x8823), "dull", bot.dull, *kinds)
        else:
            bot.press("4:C/C 26:-" if route.two else "4:C 26:-")
    note("fault" if bot.fault else "end")


def run(route: Route, name: str, seed: int, out: Path) -> None:
    bot = Bot(route.cartridge, route.six, route.hold, route.two, seed)
    menus(bot, route)
    with (out / f"{name}.log").open("w") as log:
        play(bot, route, log, route.frames)
    write(bot, out / f"{name}.txt", route.what)
