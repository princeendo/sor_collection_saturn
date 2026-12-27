"""The short routes of M4.1c: attract, options, battle, a second player who joins."""

from __future__ import annotations

from collections.abc import Callable

from whole import P1, P2, PLAY, Bot, Route

FIGHT = 0x32  # battle's play
PADS = ("R", "L", "U", "D", "RB", "LB", "B", "A", "C", "RC", "LC", "RA", "B", "-")


def menu(bot: Bot) -> None:
    while bot.ram.h(0xFB00) != 0x1A:
        bot.press("6:S 114:-")
    bot.press("60:-")


def options(bot: Bot) -> None:
    """Every row in both directions, the sound tests, the hidden stage select; out by
    EXIT."""
    menu(bot)
    japan = bot.lab.g == "j"
    bot.press("4:D 20:- 4:D 20:- 4:D 20:- 10:UB 6:UBS 120:-")
    for row in range(7):
        if 2 <= row <= 4:  # play some of each
            bot.press("4:A 90:- 4:R 12:- 4:A 90:- 4:L 12:- 4:L 12:- 4:A 90:-")
        elif row != 5:
            bot.press("4:R 12:- " * 6 + "4:L 12:- " * 6)
        elif japan:  # one screen for both kinds of pad; Up and Down choose the layout
            bot.press("4:A 120:- 4:D 20:- 4:D 20:- 4:U 20:- 4:R 20:- ")
            bot.press("4:D 20:- " * 9 + "4:U 20:- " * 9 + "4:L 20:- 4:S 90:-")
        else:  # each player's own pad
            bot.press("4:A 120:- 4:R 20:- 4:R 20:- 4:L 20:-")
            bot.press("4:-/R 20:- 4:-/R 20:- 4:-/L 20:- 4:B 90:-")
        bot.press("4:D 12:-")
    bot.press("6:S 180:-")


def battle(bot: Bot) -> None:
    """Battle by chance pads, to the result and back to the select screen or title."""
    menu(bot)
    bot.press("4:D 20:- 4:D 20:- 4:D 20:- 6:S 180:- 4:R 26:- 4:-/R 26:- 6:S/S 20:-")
    ram, seen = bot.ram, set[int]()
    while len(bot.frames) < 60000:
        mode = ram.h(0xFB00)
        seen.add(mode)
        if mode == FIGHT:
            one, two = bot.rng.choice(PADS), bot.rng.choice(PADS)
            to = "R" if ram.s(P2 + 0x40) > ram.s(P1 + 0x40) else "L"
            if bot.rng.random() < 0.4:
                one, two = to + "B" * (len(bot.frames) % 2), "LR"[to == "L"]
            bot.press(f"6:{one}/{two} 6:-/-")
        elif FIGHT in seen and mode < 0x18:
            return
        else:
            bot.press("4:S/S 56:-")


def join(bot: Bot) -> None:
    """Player 2 joins in 0.0, both pause; he says no to CONTINUE; player 1 goes on to
    GAME OVER. Life by the pads alone, one life each."""
    menu(bot)
    leave = "S" if bot.lab.g == "j" else "B"
    bot.press("4:D 20:- 4:D 20:- 6:S 120:- 4:D 12:- 4:L 12:- 4:L 12:-")
    bot.press(f"4:{leave} 180:- 4:U 20:- 4:U 20:- 6:S 180:- 6:S 20:-")
    ram = bot.ram
    while ram.h(0xFB00) != PLAY:
        bot.press("4:C 26:-")
    for _ in range(20):
        bot.decide((None, None))
    while not ram.playing(P2):
        bot.press("4:-/S 26:- 4:-/C 26:-")
    bot.press("60:- 4:S 60:- 4:S 60:- 4:-/S 60:- 4:-/S 60:-")
    bot.two = True
    for _ in range(40):
        bot.decide((None, None))
    while ram.h(0xFB00) == PLAY and len(bot.frames) < 120000:
        if ram.h(P2) == 0x5E and ram.h(P2 + 0xA0) == 3:
            bot.press("4:-/D 12:- 4:-/C 26:-")
        elif ram.h(P1) >= 0x5A:
            bot.press("4:C 26:-")
        elif ram.foes():
            bot.press("30:-")
        else:
            bot.wander()
    bot.press("1500:-")


def attract(bot: Bot) -> None:
    bot.press("30000:-")


def short(g: str, what: str, play: Callable[[Bot], None], two: bool = False) -> Route:
    return Route(g, what, hold=False, two=two, play=play)


SHORT: dict[str, Route] = {}
for tag, g in (("us", "u"), ("jp", "j"), ("eu", "e")):
    SHORT[f"{tag}-attract"] = short(g, "No input", attract)
    SHORT[f"{tag}-join"] = short(g, "Player 2 joins; CONTINUE, no; GAME OVER", join)
    SHORT[f"{tag}-options"] = short(g, "The options screen", options)
    SHORT[f"{tag}-battle"] = short(g, "Battle", battle, two=True)
