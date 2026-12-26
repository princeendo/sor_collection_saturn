# ruff: noqa: E501
"""Runs behind single statements of the record: claims.py NAME... (or all)."""

import collections
import ctypes as C
import itertools
import random
import sys

from lab import F, Lab, P

from common import boot

ROM = {g: open(P + F[g], "rb").read() for g in "uej"}  # noqa: SIM115
BUTTONS = ["-", "R", "R", "RB", "B", "BC", "A", "L", "D", "U", "R", "RC"]


def fixed(data, a):
    return int.from_bytes(data[a : a + 4], "big", signed=True) / 65536


def word(data, a):
    return data[a : a + 2].hex()


def rom():
    u, e, j = ROM["u"], ROM["e"], ROM["j"]
    assert u[0x1A8000:0x1D000A] == e[0x1A8000:0x1D000A] == j[0x1A8000:0x1D000A]
    print("driver the same; after it, to $1FFFFF, bytes that differ from the USA:")
    for g in "ej":
        print(g, sum(u[a] != ROM[g][a] for a in range(0x1D000A, 0x200000)))
    diff = [a for a in range(0x200, len(u)) if u[a] != e[a]]
    print("Europe against USA, from $200:", len(diff), "bytes,")
    groups = {  # the record's table
        "region": [(0x8A7, 0x8C0)],
        "tables": [(0x8408, 0x8736), (0x8C3A, 0x8C48)],
        "longs": [(0x8A96, 0x8AB2)],
        "words": [(0x8FD8, 0xF8B4), (0x11C70, 0x11D34)],
        "count": [(0xF8B4, 0xF8CC)],
        "pictures": [(0x49A9E, 0x49DAC)],
        "text ends": [(0x4A224, 0x4A356)],
        "animation": [(0x114DDB, 0x124EE4)],
    }
    sums = {
        name: sum(a <= d < b for d in diff for a, b in spans)
        for name, spans in groups.items()
    }
    print("  groups", sums)
    assert sum(sums.values()) == len(diff) == 162
    longs = range(0x8A96, 0x8AB2, 4)  # 16.16
    print("  longs", [f"{a:06X} {fixed(u, a)} > {fixed(e, a)}" for a in longs])
    words = sorted({a & ~1 for a in diff if a not in range(0x8A96, 0x8AB2)})
    print("  words", [f"{a:06X} {word(u, a)} > {word(e, a)}" for a in words])


def regions():
    for g in "uej":
        for region, name in enumerate(("ntsc-u", "ntsc-j", "pal")):
            lab = Lab(g, region=region, lagfree=0)
            lab.run("700:-")
            print(g, name, f"PC {lab.l.lab_pc():06X} mode {lab.h(0xFB00):02X}", end=" ")
            print("picture", lab.img()[:2])


def setup():
    """Frames per mode in which the VBlank handler did not start, up to play."""
    for g in "uej":
        lab = Lab(g, lagfree=0)
        entry = 0x1BE0 if g == "j" else 0x92E
        lab.brk(entry)
        modes = {}
        while lab.h(0xFB00) != 0x0E:
            pad = "S" if lab.f > 250 and lab.f % 120 < 6 else "-"
            lab.run("1:" + pad)
            modes[lab.f] = lab.h(0xFB00)
        started = {h[0] for h in lab.hits()}
        none = collections.Counter(m for f, m in modes.items() if f not in started)
        print(g, {f"{m:02X}": n for m, n in none.items()})


def seed():
    """The first tick of play in 0.0 at which the random seed is not 0."""
    for g in "uej":
        for buttons in (["-"], BUTTONS):
            random.seed(5)
            lab = boot(g)
            start, first = lab.f, None
            for i in range(6000):
                if i % 8 == 0:
                    pad = random.choice(buttons)
                lab.poke(0xDF6C, 52)
                lab.run("1:" + pad)
                if lab.q(0xFF00) and first is None:
                    first = (lab.f - start, hex(lab.q(0xFF00)), hex(lab.h(0xFB00)))
            print(g, "no buttons" if len(buttons) == 1 else "random", "first", first)


def inputs():
    """Axel's state and picture after each input, both kinds of pad."""
    spans = {
        "A": "4:A",
        "B": "4:B",
        "C": "4:C",
        "R R": "4:R 4:- 10:R",
        "R R B": "4:R 4:- 10:R 4:RB",
        "U U": "4:U 4:- 4:U",
        "D D": "4:D 4:- 4:D",
        "X": "4:X",
        "Y": "4:Y",
        "Z": "4:Z",
        "M": "4:M",
    }
    for g in "uej":
        for six in (0, 1):
            lab = boot(g, six=six)
            lab.run("150:-")
            held = [(lab.q(0xF704), lab.q(0xF708))]
            state = lab.save()
            print(g, "six" if six else "three", "character", lab.h(0xDF0C), end=" ")
            print("pads", [f"{a:08X} {b:08X}" for a, b in held])
            for name, span in spans.items():
                if name in "XYZM" and not six:
                    continue
                lab.load(state)
                lab.run(span)
                seen = [(lab.h(0xDF00), lab.h(0xDF0E))]
                for _ in range(30):
                    lab.run("1:-")
                    now = (lab.h(0xDF00), lab.h(0xDF0E))
                    if now != seen[-1]:
                        seen.append(now)
                print("  ", name, " ".join(f"{s:02X}/{p:02X}" for s, p in seen[:7]))


def twice():
    """The characters in play after pad 2 moved 0 to 5 times on the select screen."""
    for g in "uej":
        for pad2 in ("-", "DC"):
            lab = Lab(g)
            lab.run("250:-")
            while lab.h(0xFB00) != 0x1A:
                lab.run("6:S 114:-")
            lab.run(f"60:- 6:D 20:- 10:-/{pad2} 6:S/{pad2} 200:-")
            flag, state, pairs = lab.b(0x88F0), lab.save(), []
            for moves in range(6):
                lab.load(state)
                lab.run("4:-/R 26:- " * moves + "6:S 40:- 6:-/S 20:-")
                while lab.h(0xFB00) != 0x0E and lab.f < 6000:
                    lab.run("6:C 54:-")
                pairs.append((lab.h(0xDF0C), lab.h(0xE00C)))
            print(g, "pad 2", pad2, "$FF88F0", flag, "characters", pairs)


def cont():
    """Which button takes "CONTINUE" (state $5E), and the continues at first. Then the
    states from the last life to "GAME OVER" and mode $34, by score and continues, with
    no button and with C in state $62: state, +$A0, $FFF518, frames after the last life.
    Last, two orders of play: continued and lost again with score 0; Down, then C, at
    "CONTINUE"."""

    def lose(lab):
        lab.poke(0xDF8A, 0, 0)
        while lab.h(0xDF00) < 0x5A:
            lab.poke(0xDF6C, min(lab.b(0xDF6C), 1))
            lab.run("1:-")

    def trail(lab, name, pad="-"):
        begin, seen = lab.f, []
        while lab.h(0xFB00) == 0x0E and lab.f < begin + 9000:
            now = f"${lab.h(0xDF00):02X} {lab.sh(0xDFA0)} {lab.b(0xF518)}"
            if not seen or not seen[-1].startswith(now):
                seen.append(f"{now} at {lab.f - begin}")
            typing = lab.h(0xDF00) == 0x62 and lab.f % 40 < 4
            lab.run(f"1:{pad if typing else '-'}")
        print(name, "; ".join(seen), f"; mode ${lab.h(0xFB00):02X} at", lab.f - begin)

    for g in "uej":
        lab = boot(g)
        print(g, "continues at first", lab.h(0xDFA0), end=" ")
        lab.poke(0xDF8A, 0, 0)
        for _ in range(600):
            if lab.h(0xDF00) >= 0x5A:
                break
            lab.poke(0xDF6C, 1)
            lab.poke(0xDF8A, 0, 0)
            lab.run("10:R 10:-")
        for _ in range(900):
            if lab.h(0xDF00) == 0x5E:
                break
            lab.run("1:-")
        lab.run("30:-")
        print("state", hex(lab.h(0xDF00)), "lives", lab.sh(0xDF8A), end=" ")
        state = lab.save()
        for pad in "SABC":
            lab.load(state)
            lab.run(f"4:{pad} 10:-")
            print(pad, f"{lab.h(0xDF00):02X}", "continues", lab.h(0xDFA0), end="; ")
        lab.load(state)
        lab.run("4:C 40:-")
        states = [f"{lab.h(0xDF00):02X}"]
        while states[-1] != "02" and lab.f < 20000:
            lab.run("1:C" if lab.f % 40 < 4 and lab.h(0xDF00) == 0x5A else "1:-")
            if states[-1] != f"{lab.h(0xDF00):02X}":
                states.append(f"{lab.h(0xDF00):02X}")
        print("a character chosen:", states, "lives", lab.sh(0xDF8A), end="; ")
        lab.load(state)
        start = lab.f
        while lab.h(0xDF00) == 0x5E and lab.f < start + 4000:
            lab.run("1:-")
        print("no button", f"{lab.h(0xDF00):02X} after", lab.f - start)
        lab = boot(g)
        lab.run("60:-")
        state = lab.save()
        for score, left, pad in itertools.product((10000, 10001), range(4), "-C"):
            lab.load(state)
            lab.poke(0xDF80, *score.to_bytes(4, "big"))
            lab.poke(0xDFA0, 0, left)
            lose(lab)
            trail(lab, f"{g} score {score} continues {left} pad {pad}:", pad)
        for score, again in itertools.product((0, 20000), (True, False)):
            lab.load(state)
            lab.poke(0xDF80, *score.to_bytes(4, "big"))
            lab.poke(0xDFA0, 0, 2 if again else 3)
            lose(lab)
            while lab.h(0xDF00) != 0x5E:
                lab.run("4:C 16:-")
            lab.run("60:-")
            if again:
                while lab.h(0xDF00) >= 0x58:
                    lab.run("4:C 16:-")
                lab.run("100:-")
                now, best = lab.q(0xDF80), lab.q(0xFB36)
                name = f"{g} score {score}, continued, lost with {now} (best {best}):"
                lose(lab)
            else:
                lab.run("4:D 10:-")
                name = f"{g} score {score} continues 3, Down (+$68 {lab.b(0xDF68)}), C:"
                lab.run("4:C 10:-")
            trail(lab, name)


def difficulty():
    """The scene and the place after 4.7, for each value the menu offers."""
    for g in "uej":
        for value in (2, 4, 6, 8):
            lab = boot(g)
            lab.poke(0xFF08, 0, value)
            lab.poke(0xFB02, 0, 7, 0, 4)
            lab.poke(0xFB09, 0)
            lab.poke(0xFB00, 0, 0x20)
            scenes, modes = [], []
            for i in range(20000):
                lab.run("1:S" if i % 240 < 5 else "1:-")
                mode = lab.h(0xFB00)
                if mode == 0x26 and lab.h(0x88EC) not in scenes:
                    scenes.append(lab.h(0x88EC))
                if not modes or modes[-1] != mode:
                    modes.append(mode)
                if mode == 0x0E or mode == 0x02:
                    break
            place = f"{lab.h(0xFB04)}.{lab.h(0xFB02)}"
            print(g, "option", value, "scene", scenes, "modes", end=" ")
            print(" ".join(f"{m:02X}" for m in modes), "at", place)


def early_end():
    """Mode and state of player 1 from the end of 4.7 on: the initials ($62) or none."""
    for g in "uej":
        for option in (2, 4, 6):
            for pad in "-C":
                lab = boot(g)
                lab.poke(0xFF08, 0, option)
                lab.poke(0xDF80, *(20000).to_bytes(4, "big"))
                lab.poke(0xFB02, 0, 7, 0, 4)
                lab.poke(0xFB09, 0)
                lab.poke(0xFB00, 0, 0x20)
                seen = []
                for i in range(6000):
                    lab.run("1:C" if pad == "C" and i % 40 < 4 else "1:-")
                    now = f"{lab.h(0xFB00):02X}/{lab.h(0xDF00):02X}"
                    if not seen or seen[-1][1] != now:
                        seen.append((i, now))
                    if lab.h(0xFB00) in (0x0E, 0x34):
                        break
                print(g, "option", option, "pad", pad, end=": ")
                print(" ".join(f"{i}:{now}" for i, now in seen), flush=True)


def pause():
    for g in "uej":
        lab = boot(g)
        lab.run("150:-")
        out = [lab.b(0xF505)]
        for _ in range(2):
            lab.run("4:S 20:-")
            out.append(lab.b(0xF505))
        print(g, "$FFF505 before, after Start, after Start again", out)


def gauge():
    for g in "uej":
        lab = boot(g)
        rest = lab.save()
        for kind in range(0, 14, 2):
            lab.load(rest)
            lab.poke(0xDF0C, 0, kind)
            lab.run("150:- 4:A")
            seen = [(0, lab.h(0xF616))]
            for _ in range(900):
                lab.poke(0xDF6C, 52)
                lab.run("1:-")
                now = lab.h(0xF616)
                if now != seen[-1][1]:
                    seen.append((lab.f, now))
            steps = [(b[0] - a[0], b[1]) for a, b in itertools.pairwise(seen)][:14]
            print(g, f"character {kind:X}", steps)


def objects():
    """Slots and kinds in play in 0.0, held life, buttons by chance."""
    for g in "uej":
        random.seed(5)
        lab = boot(g)
        seen = collections.defaultdict(set)
        for i in range(6000):
            if i % 8 == 0:
                pad = random.choice(BUTTONS)
            lab.poke(0xDF6C, 52)
            lab.run("1:" + pad)
            for a in [*range(0xE000, 0xE700, 0x100), *range(0xE700, 0xF200, 0x80)]:
                if lab.h(a):
                    seen[a].add(lab.h(a + 0x0C))
        print(g, f"at {lab.h(0xFB04)}.{lab.h(0xFB02)}", end=" ")
        print({f"{a:04X}": [f"{k:02X}" for k in sorted(v)] for a, v in seen.items()})


def maps():
    """The sections whose set-up reads the three Enigma maps with an index of 0 bits."""
    for g, maps3 in (("u", (0x2C1C5E, 0x2D2560, 0x2D25B6)), ("j", ())):
        lab = Lab(g)
        entry = 0x2564 if g == "j" else 0x1592
        lab.run("250:-")
        while lab.h(0xFB00) != 0x1A:
            lab.run("6:S 114:-")
        lab.run("60:-")
        lab.brk(entry)
        state = lab.save()
        used = collections.defaultdict(list)
        for stage, sections in enumerate([3, 3, 3, 3, 8, 8, 5, 4]):
            for section in range(sections):
                lab.load(state)
                lab.clr()
                lab.poke(0xFB02, 0, section, 0, stage)
                lab.poke(0xFF18, 0, 6, 0xFF, 0xFF)
                lab.poke(0xFB06, 0, 0)
                lab.poke(0xFB00, 0, 0x0C)
                lab.run("300:-")
                for h in lab.hits():
                    a = h[3][0]
                    if h[1] == entry and ROM[g][a] == 0:
                        used[f"{a:06X}"].append(f"{stage}.{section}")
        print(g, dict(used), [f"{m:06X}" for m in maps3 if f"{m:06X}" not in used])


def flags():
    """$FFFB0C (Ash) and $FFFB0D (Shiva) over later set-ups, then a new game."""
    for g in "uej":
        lab = boot(g)
        out = []
        for stage, section, kept in (
            (0, 2, 1),
            (1, 0, 1),
            (1, 1, 0),
            (1, 2, 0),
            (2, 0, 0),
        ):
            lab.poke(0xFB02, 0, section, 0, stage)
            lab.poke(0xFB12, kept)
            lab.poke(0xFB00, 0, 0x0C)
            lab.run("400:-")
            out.append((f"{stage}.{section}", lab.b(0xFB0C), lab.b(0xFB0D)))
        lab.poke(0xFB00, 0, 0x18)
        lab.run("200:-")
        print(g, out, "menu's set-up", lab.b(0xFB0C), lab.b(0xFB0D))


def reset():
    """Where the reset that clears $FFFB0C and $FFFB0D runs, and the mode then."""
    for g in "uej":
        entry = 0x333C if g == "j" else 0x2398
        lab = Lab(g)
        lab.brk(entry)
        modes = {}
        for _ in range(20000):
            modes[lab.f + 1] = lab.h(0xFB00)
            lab.run("1:-")
        seen = [(h[0], f"{modes[h[0]]:02X}") for h in lab.hits() if h[1] == entry]
        lab = boot(g)
        lab.clr()
        lab.poke(0xFB0C, 1, 1)
        lab.poke(0xFB00, 0, 0x34)
        lab.run("2:-")
        over = [h[1] for h in lab.hits() if h[1] == entry]
        flags = lab.b(0xFB0C), lab.b(0xFB0D)
        print(g, "attract: frame, mode before it", seen, end=" ")
        print("game over: runs", len(over), "flags after it", flags)


def openings():
    """Modes and scenes ($FF88EC) in attract and from each way to start a game."""
    names = {None: "attract", 0: "1 player", 2: "2 players", 4: "options", 6: "battle"}
    for g in "uej":
        for cursor, name in names.items():
            lab = Lab(g)
            if cursor is not None:
                lab.run("250:-")
                while lab.h(0xFB00) != 0x1A:
                    lab.run("6:S 114:-")
                lab.run("60:-")
                while lab.h(0xF61E) != cursor:
                    lab.run("4:D 20:-")
            seen, start = [], lab.f
            while lab.f < start + (14500 if cursor is None else 6000):
                tap = lab.f % 60 < 6 and cursor is not None
                lab.run("1:C/C" if tap and lab.h(0xFB00) != 0x1A else "1:-")
                if lab.f == start + 1 and cursor is not None:
                    lab.run("6:S 6:-")
                mode, scene = lab.h(0xFB00), lab.h(0x88EC)
                step = f"{mode:02X}" + f".{scene:X}" * (mode in (0x24, 0x26))
                if not seen or seen[-1] != step:
                    seen.append(step)
                if mode in (0x0E, 0x1E, 0x32) and cursor is not None:
                    break
            print(g, name, "$FF88EE", lab.b(0x88EE), " ".join(seen))


def starts():
    """The modes from the menu to play, and player 2 then, for each start stage."""
    for g in "uej":
        for two in (False, True):
            for stage in range(8):
                lab = Lab(g)
                lab.run("250:-")
                while lab.h(0xFB00) != 0x1A:
                    lab.run("6:S 114:-")
                lab.run("60:- 6:D 20:-" if two else "60:-")
                lab.poke(0xFB02, 0, int(stage >= 6), 0, stage)  # as md_start_stage
                seen, start = [], lab.f
                while lab.h(0xFB00) != 0x0E and lab.f < start + 4000:
                    pads = (
                        "S" if lab.f < start + 6 else "C/C" if lab.f % 60 < 6 else "-"
                    )
                    lab.run("1:" + pads)
                    if not seen or seen[-1] != lab.h(0xFB00):
                        seen.append(lab.h(0xFB00))
                place = f"{lab.h(0xFB04)}.{lab.h(0xFB02)}"
                print(g, 1 + two, "players, stage", stage, place, end=" ")
                print(f"player 2 state {lab.h(0xE000):02X}", end=" ")
                print(" ".join(f"{m:02X}" for m in seen))


def to_options(g):
    """The options with the stage select, opened from the menu as a player does."""
    lab = Lab(g)
    lab.run("250:-")
    while lab.h(0xFB00) != 0x1A:
        lab.run("6:S 114:-")
    lab.run("60:-")
    while lab.h(0xF61E) != 6:
        lab.run("4:D 20:-")
    lab.run("10:UB 6:UBS 120:-")
    assert lab.h(0xFB00) == 0x1E and lab.b(0xF525)
    return lab


def play(lab):
    """The modes from the menu's 1 PLAYER to play."""
    while lab.h(0xF61E) != 0:
        lab.run("4:U 20:-")
    modes, start = [], lab.f
    while lab.h(0xFB00) != 0x0E and lab.f < start + 4000:
        lab.run("1:S" if lab.f < start + 6 else "1:C" if lab.f % 60 < 6 else "1:-")
        if not modes or modes[-1] != lab.h(0xFB00):
            modes.append(lab.h(0xFB00))
    return " ".join(f"{m:02X}" for m in modes)


def stage_select():
    """Pads only: which button leaves the options, then a game from the chosen stage."""
    for g in "uej":
        lab = to_options(g)
        lab.run("4:D 12:- " * 6)
        state, leaves = lab.save(), []
        for pad in "SABC":
            lab.load(state)
            lab.run(f"4:{pad} 120:-")
            if lab.h(0xFB00) == 0x1A:
                leaves.append(pad)
        print(g, "row 6, the options are left by", leaves)
        for right in range(6):
            lab.load(state)
            lab.run("4:R 12:- " * right + f"4:{leaves[0]} 120:-")
            value = lab.h(0xFF2C if g == "j" else 0xFF30)
            print(g, "Right", right, "value", value, "modes", play(lab), end=" ")
            print("at", f"{lab.h(0xFB04)}.{lab.h(0xFB02)}")


def fields():
    """The fields of the work RAM map that no other probe shows, by pads alone."""
    for g in "uej":
        lab = to_options(g)
        lab.run("4:R 12:- 4:D 12:- 4:R 12:-")
        lab.run(f"4:{'S' if g == 'j' else 'B'} 120:-")
        chosen = lab.h(0xFF08), lab.h(0xFF0A)
        play(lab)
        used = lab.h(0xFB14), lab.h(0xFB1C)
        print(g, "difficulty, lives chosen", chosen, "in use", used, end=" ")
        print("lives after this one", lab.h(0xDF8A))

        lab = boot(g, two=True)
        print("   two players, $FFFF18", lab.h(0xFF18), lab.h(0xFF1A), end=" ")
        print("characters", lab.h(0xDF0C), lab.h(0xE00C))
        lab.run("150:-")
        gauges = [lab.h(0xF616), lab.h(0xF618)]
        lab.run("4:-/A 4:-")
        gauges += [lab.h(0xF616), lab.h(0xF618)]
        print("   gauges before and after player 2's A", gauges)

        lab = boot(g)
        lab.run("150:-")
        state = lab.save()
        place = [0xDF3C, 0xDF40, 0xDF44]
        for name, span in {
            "C": "4:C 12:-",
            "R": "20:R",
            "L": "20:L",
            "U": "20:U",
        }.items():
            lab.load(state)
            was = [lab.sh(a) for a in place]
            lab.run(span)
            now = [lab.sh(a) for a in place]
            print("  ", name, was, now, "picture", f"{lab.h(0xDF0E):02X}", end=";")
        print()
        lab.load(state)
        random.seed(5)
        life, score, lives, log = lab.b(0xDF6C), lab.q(0xDF80), lab.h(0xDF8A), []
        while lab.h(0xDF8A) == lives and lab.f < 20000:
            lab.run("8:" + random.choice(BUTTONS))
            if lab.q(0xDF80) != score and len(log) < 4:
                log.append(("score", lab.q(0xDF80)))
            if lab.b(0xDF6C) != life and len(log) < 8:
                log.append(("life", lab.b(0xDF6C)))
            life, score = lab.b(0xDF6C), lab.q(0xDF80)
        print("  ", log, "lives", lives, "then", lab.h(0xDF8A), "at frame", lab.f)

        entries = collections.defaultdict(list)
        for stage, sections in enumerate([3, 3, 3, 3, 8, 8, 5, 4]):
            for section in range(int(stage >= 6), sections):
                lab.load(state)
                lab.poke(0xFB02, 0, section, 0, stage)
                lab.poke(0xFB06, 0, 0)
                lab.poke(0xFB00, 0, 0x0C)
                while lab.h(0xFB00) != 0x0E:
                    lab.run("1:-")
                now, was = lab.h(0xDF00), [lab.sh(a) for a in place]
                while lab.h(0xDF00) == now and now != 2:
                    lab.run("1:-")
                moves = [a != lab.sh(b) for a, b in zip(was, place, strict=True)]
                name = f"{now:02X} moves in height, place, depth {moves}"
                entries[name].append(f"{stage}.{section}")
        print("   state at a section's start", dict(entries))

        lab.load(state)
        lab.poke(0xFB02, 0, 0, 0, 5)
        lab.poke(0xFB06, 0, 0)
        lab.poke(0xFB00, 0, 0x0C)
        while lab.h(0xFB00) != 0x0E:
            lab.run("1:-")
        for a, b in ((4, 4), (4, 0), (2, 4), (2, 0)):  # $FF88E8, $FF881A
            lab.poke(0x88E8, 0, a)
            lab.poke(0x881A, b)
            was = lab.h(0x88EA)
            lab.run("100:-")
            print("   countdown with", a, b, "falls", was - lab.h(0x88EA), end=";")
        print()

        lab = boot(g, two=True, lagfree=0)
        lab.poke(0xFB02, 0, 4, 0, 5)
        lab.poke(0xFB06, 0, 0)
        lab.poke(0xFB00, 0, 0x0C)
        while lab.h(0xFB00) != 0x0E:
            lab.run("1:-")
        loop = 0x3DA if g == "j" else 0x3E0
        lab.brk(loop)
        lab.clr()
        was, start = lab.h(0xF608), lab.f
        for _ in range(2000):
            lab.poke(0xDF6C, 52)
            lab.poke(0xE06C, 52)
            lab.run("1:R")
        print("   5.4: $FFF608 rose", lab.h(0xF608) - was, "frames", end=" ")
        print(lab.f - start, "turns of the main loop", end=" ")
        print(sum(h[1] == loop for h in lab.hits()))

        lab.load(state)
        lab.poke(0xF616, 0, 64, 0, 48)
        lab.poke(0xF525, 1)
        lab.poke(0xF61E, 0, 4)
        lab.poke(0xFB00, 0, 0x0C)
        while lab.h(0xF616):
            lab.run("1:-")
        now = [lab.h(a) for a in (0xF616, 0xF618, 0xF61E, 0xF608)] + [lab.b(0xF525)]
        print(
            f"   in the set-up, mode ${lab.h(0xFB00):02X}, $FFF616, 618, 61E, 608, 525",
            now,
        )

        lab, was, falls = Lab(g), 0, []
        for _ in range(10000):
            lab.run("1:-")
            now = lab.h(0xF608)
            if now < was:
                falls.append(f"{lab.f} from {was} to {now} in ${lab.h(0xFB00):02X}")
            was = now
        print("   attract, lag-free, from power-on: $FFF608 set back at", falls)


def lives():
    """Lives lost to enemies (life set to 1): state $58, and the states before each."""
    for g in "uej":
        lab = boot(g)
        state, before = lab.save(), collections.defaultdict(set)
        for stage, section in ((0, 0), (1, 1), (4, 5), (7, 1)):
            lab.load(state)
            random.seed(5)
            lab.poke(0xFB02, 0, section, 0, stage)
            lab.poke(0xFB06, 0, 0)
            lab.poke(0xFB00, 0, 0x0C)
            while lab.h(0xFB00) != 0x0E:
                lab.run("1:-")
            was, start, back = lab.h(0xDF00), None, []
            for i in range(9000):
                if i % 8 == 0:
                    pad = random.choice(BUTTONS)
                lab.poke(0xDF6C, min(lab.b(0xDF6C), 1))
                lab.run("1:" + pad)
                now = lab.h(0xDF00)
                if now == was:
                    continue
                before[f"{now:02X}"].add(f"{was:02X}")
                if now == 0x58:
                    start = lab.f
                    seen = f"height {lab.sh(0xDF3C)}, lives {lab.h(0xDF8A)}"
                elif was == 0x58 and start:
                    back.append(f"{seen}, then {now:02X} after {lab.f - start}")
                was = now
                if now >= 0x5A:
                    break
            print(g, f"{stage}.{section}", back)
        print("  states before", {a: sorted(b) for a, b in sorted(before.items())})


def block(z80):
    """The block the 68000 handed to the Z80: [(track, command, bytes)], read as the Z80
    program does (its $0360 and $0430). Tracks: 0 samples, 1 to 5 the music's five FM
    channels, 6 the effects' FM channel."""
    out, at, track = [], 0x17, 0
    while track < 7:
        command = z80[at]
        at += 1
        if command == 0xFF:
            track += 1
            continue
        size = {0: 1, 1: 2, 2: 26, 3: 2, 0x10: 1, 0x11: 1}[command]
        out.append((track, command, bytes(z80[at : at + size])))
        at += size
    return out


PSG = ("tone 1", "tone 2", "tone 3", "noise")


def psg_writes(writes):
    """PSG bytes by the channel they reach: a byte without bit 7 goes to the last one
    named. "heard" counts the volume writes that are not silence."""
    seen, last = collections.Counter(), 0
    for port, byte in writes:
        if port != 4:
            continue
        if byte & 0x80:
            last = byte
        volume = last & 0x10
        seen[PSG[last >> 5 & 3] + (" volume" if volume else "")] += 1
        seen[PSG[last >> 5 & 3] + " heard"] += bool(volume and last & 15 != 15)
    return dict(sorted((+seen).items()))


def sound_calls(g):
    """The driver alone: (call(pc, d0), restart()) and the Z80's RAM."""
    lab = Lab(g)
    lab.run("200:-")
    z80, rest = lab.l.lab_z(), lab.save()

    def call(pc, d0=0):
        regs = [(C.c_uint32 * 8)() for _ in range(3)]
        regs[0][0] = d0
        assert lab.l.lab_call(pc, *regs)

    def restart():
        """Nothing plays, and the writes that silence the chips are not counted."""
        lab.load(rest)
        call(0x1A8004, 0)
        z80[4] = 0
        call(0x1A8000)
        z80[4] = 0
        lab.snd()

    return lab, z80, call, restart


# The driver's tracks: samples, FM 1 to 5, PSG tones 1 to 3; then the two effects'.
TRACKS = (0xA43E, 0x9F1E, 0x9FC2, 0xA066, 0xA2F6, 0xA39A, 0xA10A, 0xA1AE, 0xA252)
NAMES = ("samples", "FM 1", "FM 2", "FM 3", "FM 4", "FM 5", *PSG[:3])
EFFECT_FM, EFFECT_PSG = 0xA4B8, 0xA55C
LOOPS = (0x1A92DE, 0x1A9C12, 0x1A9ED4)  # a track goes back to its loop


def on(lab, track):
    return not lab.b(track) & 0x10


def channels():
    """The channels of each song, run until every track has ended or repeats itself:
    a track repeats when it goes back to its loop in the state that it had at an earlier
    return. Its state is its own $A4 bytes; +$17, the side that chance may pick, is left
    out. No track reads another's, so from there on it does the same for ever."""
    for g in "uej":
        lab, z80, call, restart = sound_calls(g)
        lab.brk(*LOOPS)
        longest = 0
        for n in range(0x24):
            restart()
            lab.clr()
            call(0x1A8004, 0x100 + n)
            open_, passes, first, last = set(TRACKS), {}, {}, 0
            ends, loops, tick = {}, {}, 0
            while open_ and tick < 2000000:
                call(0x1A8000)
                tick += 1
                for t, command, data in block(z80) if z80[4] else ():
                    if command == 0 and data[0] & 0xF0:  # key on: 0, 1, 2, 4, 5, 6
                        fm = (data[0] & 3) + 1 + 3 * (data[0] >> 2 & 1)
                        first.setdefault(f"FM {fm}", tick)
                    elif t == 0 and command == 0x10:
                        first.setdefault("samples", tick)
                z80[4] = 0
                for port, byte in lab.snd():
                    last = byte if byte & 0x80 else last
                    if (
                        port == 4
                        and tick > 1
                        and last & 0x90 == 0x90
                        and last & 15 < 15
                    ):
                        first.setdefault(PSG[last >> 5 & 3], tick)
                    elif port == 4 and last & 0xF0 == 0xE0:
                        first.setdefault("noise control", tick)
                back = {h[3][6] & 0xFFFF for h in lab.hits()}
                lab.clr()
                for t in tuple(open_):
                    if not on(lab, t):
                        ends[t] = tick
                        open_.discard(t)
                    elif t in back:
                        state = bytearray(lab.w[t : t + 0xA4])
                        state[0x17] = 0
                        was = passes.setdefault((t, bytes(state)), tick)
                        if was != tick:
                            loops[t] = tick - was
                            open_.discard(t)
            longest = max(longest, tick)
            late = {k: v for k, v in sorted(first.items()) if v > 1500}
            print(g, f"$1{n:02X}:", *sorted(first), end="; ")
            print("not before", late, end="; ") if late else None
            print("loops of", sorted(set(loops.values())), "ends at", end=" ")
            print(sorted(set(ends.values())), "known after", tick, "ticks", end=" ")
            late = {NAMES[TRACKS.index(t)]: at for t, at in ends.items() if at > 1}
            if late and loops:  # these end while the others go on
                print("ended", late, end=" ")
            print("OPEN" if open_ else "", flush=True)
        print(g, "longest run", longest)


def tick_log(lab, z80, call):
    """One tick: {track: its commands}, and {PSG channel: its bytes}."""
    call(0x1A8000)
    fm, psg, last = collections.defaultdict(list), collections.defaultdict(list), 0
    for t, command, data in block(z80) if z80[4] else ():
        fm[t].append((command, bytes(data)))
    z80[4] = 0
    for port, byte in lab.snd():
        if port == 4:
            last = byte if byte & 0x80 else last
            psg[PSG[last >> 5 & 3]].append(byte)
    return fm, psg


def effects():
    """$320 (the game asks for it; its data are song $120's) and every number of $3xx and
    $4xx with data of its own, asked for 400 ticks into song $105,
    beside the same ticks without it: what changes, until 100 ticks after its end, and
    whether the music has its channel back. Then how long each lasts alone."""
    for g in "uej":
        lab, z80, call, restart = sound_calls(g)
        restart()
        call(0x1A8004, 0x105)
        for _ in range(400):
            tick_log(lab, z80, call)
        here = lab.save()
        plain = [tick_log(lab, z80, call) for _ in range(3000)]
        groups, long = collections.defaultdict(list), []
        for at in (0x20, *range(0x40, 0x100)):
            if not any(lab.rom[0x1AA6E4 + 4 * at : 0x1AA6E8 + 4 * at]):
                continue
            n = (0x400 if at >= 0xA0 else 0x300) + at
            track = EFFECT_FM if n < 0x400 else EFFECT_PSG
            lab.load(here)
            z80[4] = 0
            call(0x1A8004, 0x300000 | n)
            changed, keys, others, end, back = set(), set(), set(), 0, True
            for tick in range(3000):
                fm, psg = tick_log(lab, z80, call)
                was_fm, was_psg = plain[tick]
                changed |= {f"FM {t}" for t in range(1, 6) if fm[t] != was_fm[t]}
                changed |= {t for t in PSG if psg[t] != was_psg[t]}
                keys |= {d[0] & 7 for c, d in fm[6] if c == 0 and d[0] & 0xF0}
                others |= {f"${d[0]:X}" for c, d in fm[6] if c == 3}
                if end and n < 0x400:  # the music writes to channel 3 as without it
                    back &= [c for c, _d in fm[3]] == [
                        c for c, _d in was_fm[3]
                    ] or tick < end + 60
                elif end and tick > end + 60:
                    back &= psg["tone 3"] == was_psg["tone 3"]
                if not end and not on(lab, track):
                    end = tick + 1
                if end and tick > end + 100:
                    break
            key = [tuple(sorted(x)) for x in (changed, keys, others)]
            groups[(*key, bool(end), back)].append((n, end))
        for (changed, keys, others, ended, back), found in groups.items():
            print(
                g, len(found), "effects: change", *changed, "| keys", *keys, end=" | "
            )
            print(
                "command 3 to", *others, "|", "ended" if ended else "NOT ENDED", end=" "
            )
            print("given back" if back else "NOT AS BEFORE", end=" ")
            print(
                "in ticks", min(e for _n, e in found), "to", max(e for _n, e in found)
            )
            print("  ", *(f"{n:X}" for n, _e in found))
            long += [n for n, e in found if not e]
        regs = [(C.c_uint32 * 8)() for _ in range(3)]
        for n in long:
            restart()
            call(0x1A8004, 0x300000 | n)
            tick, ram = 0, lab.l.lab_w()
            while not ram[EFFECT_FM] & 0x10 and tick < 5000000:
                assert lab.l.lab_call(0x1A8000, *regs)
                z80[4] = 0
                tick += 1
                if tick % 1000 == 0:
                    lab.snd()
            print(g, f"${n:X} alone: over after", tick, "ticks")


def commands():
    """The numbers below $100: what each does to a song and to an effect."""
    names = ("samples", "FM 1", "FM 2", "FM 3", "FM 4", "FM 5", *PSG[:3])
    every = (*TRACKS, EFFECT_FM, EFFECT_PSG)
    for g in "uej":
        lab, z80, call, restart = sound_calls(g)

        def ask(number, lab=lab, call=call):
            call(0x1A8004, number)
            return lab.l.lab_d0()

        def ticks(count, lab=lab, z80=z80, call=call):
            return [tick_log(lab, z80, call) for _ in range(count)]

        def fades(lab=lab):
            return [lab.b(t + 0x70) for t in every]

        def begin(song, restart=restart, ask=ask, ticks=ticks):
            restart()
            ask(song)
            ticks(400)

        for song in (0x101, 0x105, 0x118):
            begin(song)
            here = lab.save()
            for number in (0, 1, 3):
                lab.load(here)
                ask(number)
                last, ended, levels, steps = {}, {}, [], []
                for tick in range(1, 401):
                    ((fm, psg),) = ticks(1)
                    for t, name in enumerate(names):
                        if psg.get(name) or any(c < 3 or c == 0x10 for c, _d in fm[t]):
                            last[name] = tick
                        if not on(lab, TRACKS[t]):
                            ended.setdefault(name, tick)
                    for byte in psg["tone 3"]:
                        if byte & 0xF0 == 0xD0 and (
                            not levels or levels[-1][1] != byte & 15
                        ):
                            levels.append((tick, byte & 15))
                    if not steps or steps[-1][1] != fades()[1]:
                        steps.append((tick, fades()[1]))
                print(g, f"${song:X}, then {number}: last write", last)
                print("   tracks end", ended)
                print("   fade", *steps[:3], "...", steps[-1], "tone 3", *levels[:20])
        for then in (None, 0x300341, 0x105, 0):  # 1 with two effects at work
            begin(0x105)
            ask(0x300372)
            ask(0x3004A4)
            ask(1)
            ended = {}
            for tick in range(1, 401):
                if tick == 11 and then is not None:
                    ask(then)
                ticks(1)
                for t in (TRACKS[1], EFFECT_FM, EFFECT_PSG):
                    if not on(lab, t):
                        ended.setdefault(f"{t:X}", tick)
            shown = "nothing" if then is None else f"{then & 0xFFFF:X}"
            print(
                g, f"1 with $372, $4A4; after 10 ticks {shown}: ended", ended, fades()
            )
        lab.load(here)
        ask(3)
        ticks(100)
        print(
            g, "3, 100 ticks on:", fades(), "tracks on", sum(on(lab, t) for t in TRACKS)
        )
        ask(4)
        for n in (30, 60):
            ticks(n)
            print(g, f"then 4, {n} more:", fades(), f"flags {lab.b(0x9F18):02X}")
        begin(0x105)
        here = lab.save()
        plain = ticks(300)
        lab.load(here)
        ask(0)
        wrote = sum(bool(p) or any(f.values()) for f, p in ticks(100)[1:])
        ask(2)
        after = ticks(300)
        for off in (0, 1):
            a, b = plain[20 + off :], after[20:]
            same = [
                t
                for t in range(1, 6)
                if all(x[0][t] == y[0][t] for x, y in zip(a, b, strict=False))
            ]
            print(
                g,
                f"0: {wrote} ticks of 99 write; then 2: FM tracks as before, {off} later:",
                same,
            )
        for number in (5, None):
            begin(0x105)
            if number:
                ask(number)
            tick = 400
            while any(on(lab, t) for t in TRACKS) and tick < 20000:
                ticks(1)
                tick += 1
            print(
                g,
                "$105 with",
                number,
                "over at tick",
                tick if tick < 20000 else "never",
            )
        restart()
        ask(0x105)
        print(g, f"6 gives {ask(6):X} in $105,", end=" ")
        ask(0x300341)
        ask(0x3004A0)
        print(f"{ask(6):X} with $341 and $4A0,", end=" ")
        ask(0)
        print(f"{ask(6):X} after 0; refused:", end=" ")
        refused = [n for n in range(0x100) if ask(n) == 0xFFFFFFFF]
        print(f"${refused[0]:X} to ${refused[-1]:X}, {len(refused)};", end=" ")
        print(
            "$500 up:", all(ask(n) == 0xFFFFFFFF for n in range(0x500, 0x10000, 0x55))
        )


def sound_test():
    """The number that the sound test sends for each value of its three rows."""
    tables = {"u": (0x4AD70, 0x4C764, 0x4AFA4), "j": (0xC14, 0x17A4, 0xE24)}
    for g in "uej":
        lab, tabs = to_options(g), tables["j" if g == "j" else "u"]
        lab.brk(0x1A8004)
        z80, rest = lab.l.lab_z(), lab.save()
        for row, (table, size) in enumerate(zip(tabs, (37, 104, 42), strict=True)):
            wrong = 0
            lab.load(rest)
            lab.run(" ".join(["4:D 12:-"] * (row + 2)))
            here = lab.save()
            for k in range(size):
                lab.load(here)
                lab.poke(0xFF0C + 2 * row, 0, k)
                lab.clr()
                for pad in "AAAA------------":
                    lab.run("1:" + pad)
                    z80[4] = 0
                sent = [h[2][0] & 0xFFFF for h in lab.hits() if h[1] == 0x1A8004]
                base = (0x100, 0x300, 0x200 if k < 39 else 0x400)[row]
                wrong += base + lab.rom[table + k] not in sent
            print(
                g, ("music", "effects", "voices")[row], size, "values,", wrong, "wrong"
            )


def stars():
    """The lowest score for each star, by character, and the stars after a lost life."""

    def put(lab, a, v):
        lab.poke(a, *v.to_bytes(4, "big"))

    for g in "uej":
        lab = boot(g)
        lab.run("120:-")
        rest = lab.save()

        def count(score, kind, battle, base, lab=lab, rest=rest):
            lab.load(rest)
            lab.poke(0xDF0C, 0, kind)
            lab.poke(0x88EE, battle)
            put(lab, 0xDF80, score)
            put(lab, 0xDFEA, base)
            lab.poke(0xDFE9, 0)
            lab.run("3:-")
            return lab.b(0xDFE9)

        for battle in (0, 1):
            for base in (0, 5000):
                for kind in range(0, 14, 2):
                    first = []
                    for n in range(1, 1 + count(300000, kind, battle, base)):
                        low, high = 0, 300000
                        while high - low > 1:
                            mid = (low + high) // 2
                            if count(mid, kind, battle, base) >= n:
                                high = mid
                            else:
                                low = mid
                        first.append(high)
                    print(
                        g,
                        f"battle {battle} +$EA {base} kind {kind:X}:",
                        first or "none",
                    )
        for n in range(4):
            lab.load(rest)
            put(lab, 0xDF80, 130000)
            put(lab, 0xDFEA, 130000 - 40000 * n)
            lab.run("3:-")
            had, lives = lab.b(0xDFE9), lab.sh(0xDF8A)
            for _ in range(900):
                if lab.sh(0xDF8A) != lives:
                    break
                lab.poke(0xDF6C, 1)
                lab.run("5:R 5:-")
            lab.run("120:-")
            print(g, "a life lost with", had, "stars: then", lab.b(0xDFE9), end=", ")
            print("score", lab.q(0xDF80), "+$EA", lab.q(0xDFEA))
        lab.load(rest)  # the last life, with three stars; then a character is chosen
        put(lab, 0xDF80, 130000)
        lab.poke(0xDF8A, 0, 0)
        lab.run("3:-")
        print(g, "the last life lost with", lab.b(0xDFE9), "stars:", end=" ")
        for state in (0x5E, 0x5A, 0x02):
            for i in range(3000):
                if lab.h(0xDF00) == state:
                    break
                if state == 0x5E:
                    lab.poke(0xDF6C, min(1, lab.b(0xDF6C)))
                    lab.run("5:R 5:-")
                else:
                    lab.run("4:C 36:-" if i % 4 == 0 else "10:-")
            shown = [lab.b(0xDFE9), lab.q(0xDF80), lab.q(0xDFEA)]
            print(f"state {lab.h(0xDF00):02X} stars, score, +$EA", shown, end="; ")
        print()


def ranges():
    """The places that the hit test's window and the doors of stage 5 take, by calls."""
    ways_in = {"u": (0x253F8, 0x2A40, 0x2AD8), "j": (0x26146, 0x39B0, 0x3A1E)}
    regs = [(C.c_uint32 * 8)() for _ in range(3)]
    for g in "uej":
        lab, (window, door, table) = boot(g), ways_in["j" if g == "j" else "u"]
        rest, rom = lab.save(), lab.rom
        regs[1][3], screen = 0xFFFFE100, lab.sh(0xF710)
        hit = []
        for d in range(-400, 800):
            lab.load(rest)
            lab.poke(0xE140, *((screen + d) & 0xFFFF).to_bytes(2, "big"))
            assert lab.l.lab_call(window, *regs)
            hit += [d] if not lab.l.lab_sr() & 1 else []
        print(g, "hit window", hit[0], "to", hit[-1], len(hit), "places")

        def taken(kind, place, depth, up=1, who=0, lab=lab, rest=rest, door=door):
            lab.load(rest)
            lab.poke(0x8823, 1)
            lab.poke(0x8894, kind)
            lab.poke(0xF512, 0)
            if who:  # player 2 is in play and player 1 is away, without Up
                lab.poke(0xE000, 0, 2)
                lab.poke(0xDF40, 0, 100)
            lab.poke(0xF708 if who else 0xF704, up)
            lab.poke(0xF704 if who else 0xF708, 0)
            lab.poke(0xDF40 + who, *place.to_bytes(2, "big"))
            lab.poke(0xDF44 + who, 0, depth)
            assert lab.l.lab_call(door, *regs)
            return lab.b(0x88E3) if lab.b(0xF512) else 0

        for kind in range(3):
            at = table + int.from_bytes(
                rom[table + 2 * kind : table + 2 * kind + 2], "big"
            )
            for k in range(int.from_bytes(rom[at : at + 2], "big") + 1):
                place = int.from_bytes(rom[at + 2 + 4 * k : at + 4 + 4 * k], "big")
                near = [d for d in range(-40, 41) if taken(kind, place + d, 160)]
                deep = [d for d in range(256) if taken(kind, place, d)]
                print(g, f"door {taken(kind, place, 160)} at {place}:", end=" ")
                print(
                    f"{near[0]} to {near[-1]}, {len(near)}; depth to {deep[-1]};",
                    end=" ",
                )
                print("without Up", taken(kind, place, 160, 0), end="; ")
                print("player 2 alone at it", taken(kind, place, 160, 1, 0x100))


def driver():
    """Who does what: the driver called with one request, 200 ticks, the Z80's flag
    cleared after each; then what it costs and hands over in attract and in play."""
    for g in "uej":
        lab, z80, call, restart = sound_calls(g)
        for number in (0x101, 0x211, 0x00300341, 0x003004A0):
            restart()
            call(0x1A8004, number)
            seen = collections.Counter()
            for _ in range(200):
                call(0x1A8000)
                for track, command, data in block(z80) if z80[4] else ():
                    note = command in (1, 3) and 0xA0 <= data[0] < 0xA8
                    kind = "note" if note else f"command {command:X}"
                    seen[f"track {track} {kind}"] += 1
                    if track == 0 and command >= 0x10:
                        seen[f"sample {data[0]:X}"] += 1
                z80[4] = 0
            psg = psg_writes(lab.snd())
            print(g, f"${number & 0xFFFF:X}: PSG {psg}", dict(sorted(seen.items())))

        for name in ("attract", "play"):
            for answered in (False, True):
                lab = Lab(g, lagfree=0) if name == "attract" else boot(g, lagfree=0)
                z80, first = lab.l.lab_z(), lab.f
                lab.l.lab_cost.restype = C.c_uint64
                was = [lab.l.lab_cost(k) for k in range(4)]
                count = collections.Counter()
                random.seed(5)
                for i in range(6000):
                    if i % 8 == 0:
                        pad = random.choice(BUTTONS) if name == "play" else "-"
                    if name == "play":
                        lab.poke(0xDF6C, 52)
                    lab.run("1:" + pad)
                    if answered and z80[0] == 0xC3 and z80[4]:  # the program is there
                        seen = block(z80)
                        count["blocks"] += 1
                        count["with FM notes"] += any(
                            c in (1, 3) and 0xA0 <= d[0] < 0xA8 for _, c, d in seen
                        )
                        count["samples"] += sum(c >= 0x10 for t, c, _ in seen if t == 0)
                        z80[4] = 0
                cost = [
                    (lab.l.lab_cost(k) - was[k]) // (lab.f - first) for k in range(4)
                ]
                print(g, name, "Z80 answers" if answered else "Z80 silent", end=": ")
                print("a frame, driver / all outside the wait: instructions", end=" ")
                print(
                    cost[0], "/", cost[1], "cycles", cost[2], "/", cost[3], dict(count)
                )


def judge():
    """What came before mode $34: losses, each ending, attract."""
    for g in "uej":

        def watch(name, lab, g=g):
            before, over = lab.h(0xFB00), 0
            for _ in range(30000):
                now = lab.h(0xFB00)
                if now == 0x34:
                    break
                before, over = now, over | lab.b(0xF518)
                lab.run("1:-")
            states = f"{lab.h(0xDF00):02X} {lab.h(0xE000):02X}"
            print(g, f"{name}: ${lab.h(0xFB00):02X} after ${before:02X}", end=", ")
            print(
                f"scene {lab.h(0x88EC):X}, players {states}, $FFF518 was {over}", end=""
            )
            begin, seen = lab.f, []
            while over and lab.b(0xF518) and lab.f - begin < 30000:
                if lab.h(0xFB00) not in seen:
                    seen.append(lab.h(0xFB00))
                lab.run("1:-")
            if over:
                modes = " ".join(f"${m:02X}" for m in seen)
                print(f", 0 again after {lab.f - begin} frames, modes {modes}", end="")
            print()

        watch("attract", Lab(g))
        for two in (False, True):
            for left, score in itertools.product((0, 1, 3), (0, 20000)):
                lab = boot(g, two=two)
                for a in (0xDF00, 0xE000)[: 1 + two]:
                    lab.poke(a + 0x80, *score.to_bytes(4, "big"))
                    lab.poke(a + 0x8A, 0, 0)
                    lab.poke(a + 0xA0, 0, left)
                while lab.h(0xDF00) < 0x5A or lab.h(0xE000) < 0x5A:
                    for a in (0xDF00, 0xE000):
                        lab.poke(a + 0x6C, min(lab.b(a + 0x6C), 1))
                    lab.run("10:R/R 10:-")
                watch(f"loss, {1 + two} players, {left} continues, {score}", lab)
        lab = boot(g)
        state = lab.save()
        cases = [(6, 0), (6, 1), (7, 0)] + [(0xE, 0)] * (g != "j")
        for scene, flag in cases:
            lab.load(state)
            lab.poke(0x88EC, 0, scene)
            lab.poke(0x88F2, flag)
            lab.poke(0xFB00, 0, 0x24)
            watch(f"scene {scene:X}" + "+" * flag, lab)


def ways():
    """The four places in 4.0 that choose the way: $FF8823 set, the player walks."""
    table = {"u": 0x2CD4, "e": 0x2CD4, "j": 0x3C1A}
    for g in "uej":
        lab = boot(g)
        lab.poke(0xFB02, 0, 0, 0, 4)
        lab.poke(0xFB06, 0, 0)
        lab.poke(0xFB00, 0, 0x0C)
        while lab.h(0xFB00) != 0x0E:
            lab.run("1:-")
        lab.run("60:-")
        state = lab.save()
        for wait in (0, 1, 40, 273):  # frames in 4.0 before the flag; another seed
            lab.load(state)
            lab.poke(0xFF00, 1, 2, 3, wait & 255)
            lab.run(f"{wait}:-" if wait else "")
            lab.poke(0x8823, 1)
            start = lab.f
            while not lab.h(0xFB02):
                lab.run("1:-")
            print(g, "no choice: after", lab.f - start, "frames on to 4.", end="")
            print(lab.h(0xFB02))
        for way in range(4):
            at = table[g] + 14 * way
            left, right, near, far = (
                int.from_bytes(ROM[g][at + 2 * i : at + 2 * i + 2], "big")
                for i in range(4)
            )
            x, y = (left + right) // 2, (max(near, 168) + far) // 2
            y = 165 if way == 0 else y
            lab.load(state)
            lab.poke(0x8823, 1)
            for _ in range(410):
                place, depth = lab.sh(0xDF40), lab.sh(0xDF44)
                pad = "R" * (place < x - 3) + "L" * (place > x + 3)
                pad += "D" * (depth < y - 1) + "U" * (depth > y + 1)
                if not pad:
                    break
                lab.run("1:" + pad)
            there, out = lab.save(), []
            for pad in "BAC-":
                lab.load(there)
                lab.run(f"4:{pad} 4:-")
                out.append(f"{pad}: {lab.b(0xFB08)}")
            print(
                g, f"place {left} to {right - 1}, depth {near} to {far - 1};", end=" "
            )
            print("at", place, depth, "way after", out, end=" ")
            lab.load(there)
            lab.run("4:B")
            while not lab.h(0xFB02):
                lab.run("1:-")
            print("B leads to 4.", lab.h(0xFB02))
        ways_of_two(g)


def go_to(lab, stage, section):
    lab.poke(0xFB02, 0, section, 0, stage)
    lab.poke(0xFB06, 0, 0)
    lab.poke(0xFB00, 0, 0x0C)
    while lab.h(0xFB00) != 0x0E:
        lab.run("1:-")


def toward(lab, player, place, depth):
    """The pad that brings a player to a place, or "-" when there."""
    x, y = lab.sh(player + 0x40), lab.sh(player + 0x44)
    pad = "R" * (x < place - 3) + "L" * (x > place + 3)
    return pad + "D" * (y < depth - 1) + "U" * (y > depth + 1) or "-"


def ways_of_two(g):
    """4.0 with two players, put by hand on the first screen. The flag is set by hand; the
    one who chooses then walks to the place by the pad and presses B."""
    lab = boot(g, two=True)
    go_to(lab, 4, 0)
    lab.run("60:-")
    state = lab.save()
    spots = {1: (297, 165), 2: (384, 172), 3: (450, 216), 4: (309, 219)}
    cases = []  # name, player 1, player 2, who walks and presses, where, who is out
    for way in spots:
        for left in (250, 310):
            name = f"way {way}, 2 at place {left}: 1 presses"
            cases.append((name, (240, 200), (left, 172), 0, way, None))
    cases += [
        ("way 4: 1 presses, then 2 presses C", (240, 200), (250, 172), 0, 4, "C"),
        (
            "way 4: 1 presses at once, 2 at depth 200",
            spots[4],
            (250, 200),
            0,
            4,
            "at once",
        ),
        ("way 4: 2 presses", (150, 172), spots[4], 1, 4, None),
        ("way 4: 2 presses, 1 is out", (150, 172), spots[4], 1, 4, "out"),
        ("no pad, both at the left", (130, 200), (72, 200), 0, 0, None),
        ("no pad, 1 left, 2 right", (130, 200), (300, 172), 0, 0, None),
        ("no pad, both at the left, 2 is out", (130, 200), (72, 200), 0, 0, "out"),
    ]
    for name, one, two, who, way, more in cases:
        lab.load(state)
        for player, (place, depth) in ((0xDF40, one), (0xE040, two)):
            lab.poke(player, *place.to_bytes(2, "big"), 0, 0, 0, depth, 0, 0)
        if more == "out":
            lab.poke(0xE000 if way == 0 else 0xDF00, 0, 0x60)
        lab.poke(0x8823, 1)
        start, before = lab.f, "-/" * who
        lab.run("2:-" if more == "at once" else "100:-")
        while way and more != "at once" and lab.f < start + 500:
            pad = toward(lab, (0xDF00, 0xE000)[who], *spots[way])
            if pad == "-":
                break
            lab.run(f"1:{before}{pad}")
        shown = f"2 in state {lab.h(0xE000):02X} at depth {lab.sh(0xE044)}; "
        lab.run(f"4:{before}B 4:-" if way else "1:-")
        shown += f"way {lab.b(0xFB08)}"
        while not lab.h(0xFB02) and lab.f < start + 4000:
            lab.run("6:-/C 6:-" if more == "C" else "1:-")
        print(g, name, "->", shown, "; on to 4.", end="")
        print(lab.h(0xFB02), "after", lab.f - start)


def ends():
    """How a cleared section ends with one and two players, no pads: $FF8823 set by hand,
    and $FFF50E where the game's own table has 1. Each case prints the frames to the fade,
    the picture's left edge and each player's place, depth and +$AF then. "target": the section's word in the
    table of $008214. "held": kept standing until the fade, for 1,000 frames at most. In 3.1 the player is put past
    the target, at four depths, and kept there for 100 frames.
    Then the countdown of 5.0 with one and two players."""
    for g in "uej":
        table = 0x3396E if g == "j" else 0x326B8
        assert ROM[g][table - 16 : table - 8] == bytes((2, 2, 2, 2, 7, 7, 4, 3))
        places = [(1, 0), (2, 0), (3, 0), *((4, n) for n in range(1, 7)), (5, 1)]
        goals = 0x8F7C if g == "j" else 0x8214
        for two in (False, True):
            lab = boot(g, two=two)
            rest = lab.save()
            for stage, section in [*places, (6, 1), (7, 1)]:
                lab.load(rest)
                go_to(lab, stage, section)
                lab.run("150:-")
                state, out = lab.save(), []
                walks = ROM[g][table + 8 * stage + section]
                line = goals + int(word(ROM[g], goals + 2 * stage), 16)
                goal = int(word(ROM[g], line + 4 * section + 2), 16)
                for case in ("both", "2 out", "2 held", "1 held")[: 4 if two else 1]:
                    lab.load(state)
                    lab.poke(0x8823, 1)
                    lab.poke(0xF50E, walks)
                    if case == "2 out":
                        lab.poke(0xE000, 0, 0x60)
                    frames = 0
                    while not lab.b(0xF50F) and frames < 3000:
                        if case.endswith("held") and frames < 1000:
                            at = 0xDF00 if case[0] == "1" else 0xE000
                            lab.poke(at, 0, 2)
                            lab.poke(at + 0x40, 1, 0)
                        lab.run("1:-")
                        frames += 1
                    at = [
                        (lab.sh(p + 0x40), lab.sh(p + 0x44), lab.b(p + 0xAF))
                        for p in (0xDF00, 0xE000)[: 1 + two]
                    ]
                    edge = lab.sh(0xF710)
                    out.append(f"{case if two else 'one'} {frames} edge {edge} at {at}")
                print(
                    g, 1 + two, "players", f"{stage}.{section} walks {walks}", end=" "
                )
                print("target", goal, *out, sep="; ")
            lab.load(rest)
            go_to(lab, 3, 1)
            lab.run("150:-")
            state = lab.save()
            for depth in (170, 199, 200, 205):
                lab.load(state)
                lab.poke(0x8823, 1)
                lab.poke(0xF50E, 1)
                frames = 0
                while not lab.b(0xF50F) and frames < 1000:
                    for p in (0xDF00, 0xE000)[: (1 + two) * (frames < 100)]:
                        lab.poke(p + 0x40, 1330 >> 8, 1330 & 255)
                        lab.poke(p + 0x44, 0, depth)
                    lab.run("1:-")
                    frames += 1
                at = lab.sh(0xDF40), lab.sh(0xDF44)
                print(g, 1 + two, "players, 3.1 from 1330,", depth, end=" ")
                print("fade after", frames, "at", at)
            lab.load(rest)
            go_to(lab, 5, 0)
            lab.run("60:-")
            lab.poke(0x88E8, 0, 4)
            before = lab.h(0x88EA)
            lab.run("100:-")
            print(
                g, 1 + two, "players, countdown in 100 frames", before - lab.h(0x88EA)
            )


def enemies():
    """How slots $FFE100 to $FFE600 come free, in 14 sections, life held."""
    places = [(0, 0), (0, 1), (0, 2), (1, 0), (1, 2), (2, 0), (2, 2)]
    places += [(3, 2), (4, 0), (4, 6), (5, 0), (6, 1), (7, 1), (7, 3)]
    for g in "uej":
        lab = boot(g)
        state = lab.save()
        free, after, low = (collections.Counter() for _ in range(3))
        equal, frames, bars = 0, 0, []
        for stage, section in places:
            place = f"{stage}.{section}"
            lab.load(state)
            random.seed(stage * 8 + section)
            lab.poke(0xFB02, 0, section, 0, stage)
            lab.poke(0xFB06, 0, 0)
            lab.poke(0xFB00, 0, 0x0C)
            while lab.h(0xFB00) != 0x0E:
                lab.run("1:-")
            was = {}
            for i in range(5000):
                if i % 8 == 0:
                    pad = random.choice([*BUTTONS, "B", "B", "R"])
                if lab.h(0xDF00) < 0x58:
                    lab.poke(0xDF6C, 52)
                lab.run("1:" + pad)
                if lab.h(0xFB00) != 0x0E:
                    break
                used = 0
                for a in range(0xE100, 0xE700, 0x100):
                    now, kind = lab.h(a), lab.h(a + 0x0C)
                    life, more = lab.b(a + 0x6C), lab.h(a + 0x8A)
                    used += now != 0
                    old = was.get(a, (0, 0, 0, 0))
                    if old[0] and not now:
                        free[f"{old[0]:02X}"] += 1
                    if old[0] in (6, 8) and now != old[0]:
                        dead = "life 0" if old[2] == 0 or old[2] > 200 else "life left"
                        after[f"{old[0]:02X}, {dead} -> {now:02X}"] += 1
                    if now not in (0, 6, 8) and life == 0:
                        low[f"{kind:02X} in {now:02X}"] += 1
                    if old[0] and now and old[1] == kind and more == old[3] - 1:
                        bars.append(f"{place} {kind:02X}: {old[2]} to {life}, {more}")
                    was[a] = (now, kind, life, more)
                frames += 1
                equal += used == lab.b(0xF55C)
        lab.load(state)
        lab.run("300:-")
        there = [a for a in range(0xE100, 0xE700, 0x100) if lab.h(a)]
        for a in there:
            lab.poke(a + 0x6C, 0)
        lab.run("600:-")
        print(g, "life set to 0 by hand, 600 frames later: states", end=" ")
        print([f"{lab.h(a):02X}" for a in there])
        print(g, "slot free after state", dict(free), "after 6 and 8", dict(after))
        print("  frames with life 0 in another state", dict(low), "life bars", bars)
        print("   $FFF55C is the count of used slots in", equal, "of", frames, "frames")


def scene_ends():
    """What each scene leads to with no button pressed ($FF88F2 = 1 after the +)."""
    for g in "uej":
        lab = boot(g)
        state = lab.save()
        cases = [(k, 0) for k in range(14 if g == "j" else 15)] + [(6, 1)]
        for scene, flag in cases:
            lab.load(state)
            lab.poke(0x88EC, 0, scene)
            lab.poke(0x88F2, flag)
            lab.poke(0x88F1, 1)
            lab.poke(0xFB00, 0, 0x24)
            seen = []
            for _ in range(30000):
                assert lab.run("1:-")
                mode = lab.h(0xFB00)
                step = f"{mode:02X}"
                if mode in (0x24, 0x26):
                    step += f".{lab.h(0x88EC):X}"
                if not seen or seen[-1] != step:
                    seen.append(step)
                if mode in (0x02, 0x04, 0x08, 0x0E):
                    break
            print(g, f"scene {scene:X}" + "+" * flag, "->", " ".join(seen))


def countdown():
    """The countdown of 5.0 at its start, for each value of the difficulty option."""
    for g in "uej":
        for value in (2, 4, 6, 8):
            lab = boot(g)
            lab.poke(0xFF08, 0, value, 0, 5)
            lab.poke(0xFB00, 0, 0x18)
            lab.run("200:- 6:C 180:-")
            lab.poke(0xFB02, 0, 0, 0, 5)
            lab.run("6:C 20:-")
            while lab.h(0xFB00) != 0x0E and lab.f < 9000:
                lab.run("6:C 54:-")
            place = f"{lab.h(0xFB04)}.{lab.h(0xFB02)}"
            print(g, "option", value, "at", place, "countdown", lab.h(0x88EA), end=" ")
            print("$FFFB14", lab.h(0xFB14), "$FFFB1C", lab.h(0xFB1C))


def readers():
    """Which code reads Z80 RAM, and which the driver's work RAM, outside the driver."""
    for g in "uej":
        lab = Lab(g, lagfree=0)
        z80 = lab.l.lab_z()
        lab.l.lab_readers.restype = C.POINTER(C.c_uint32)
        lab.l.lab_reads()

        def go(n, pads, lab=lab, z80=z80):
            for i in range(n):
                lab.poke(0xDF6C, *([52] if lab.h(0xFB00) == 0x0E else []))
                assert lab.run("1:" + pads[i // 8 % len(pads)])
                z80[4] = 0

        go(6000, ["-"])
        random.seed(5)
        for stage, sections in enumerate([3, 3, 3, 3, 8, 8, 5, 4]):
            for section in range(int(stage >= 6), sections):
                lab.poke(0xFB02, 0, section, 0, stage)
                lab.poke(0xFF18, 0, 6, 0xFF, 0xFF)
                lab.poke(0xDF00, 0, 0x58)
                lab.poke(0xDF0C, 0, 6)
                lab.poke(0xFB06, 0, 0)
                lab.poke(0xFB00, 0, 0x0C)
                go(900, random.choices(BUTTONS, k=40))
        for driver, name in enumerate(("Z80 RAM", "the driver's work RAM")):
            n = lab.l.lab_readers(driver)
            pcs = [a for a in range(0x400000) if n[a]]
            out = [f"{a:06X}" for a in pcs if not 0x1A8000 <= a < 0x1D000A]
            print(g, name, "readers", len(pcs), "outside the driver", out)


def queue():
    """The sound queue's rules, by calling its two routines on a made-up queue."""
    full = [0x211, 0x212, 0x213, 0x311, 0x214, 0x215, 0x216, 0x217]
    cases = {
        "$345 on a full queue": (full, 0x345),
        "$2AA on a full queue": (full, 0x2AA),
        "$2AA on a full queue without $3xx": ([0x211] * 8, 0x2AA),
        "$4A0 on an empty queue": ([0] * 8, 0x4A0),
        "$4A0 behind one entry": ([0x211] + [0] * 7, 0x4A0),
        "$345 behind one entry": ([0x211] + [0] * 7, 0x345),
    }
    for g in "uej":
        put, send = (0x4184, 0x41C8) if g == "j" else (0x326E, 0x32B2)
        lab = Lab(g)
        lab.run("5:-")

        def call(pc, d0, entries, lab=lab):
            regs = [(C.c_uint32 * 8)() for _ in range(3)]
            regs[0][0] = d0
            lab.poke(0xF790, *b"".join(x.to_bytes(4, "big") for x in entries))
            assert lab.l.lab_call(pc, *regs)
            return [f"{lab.q(0xF790 + 4 * i):X}" for i in range(8)]

        for name, (entries, number) in cases.items():
            print(g, name, "->", *call(put, number, entries))
        lab.poke(0xF505, 1)
        print(g, "sent while paused ->", *call(send, 0, full))


def priority():
    """A request at priority $40, then others: D0 on return, and whose data the class's
    track holds; then the low one sent from the queue: the sends until its slot is free."""
    classes = {  # two numbers, and the field of the track that tells them apart
        "$1xx": (0x101, 0x102, 0x9F1E + 2, 4),
        "$2xx": (0x211, 0x212, 0xA43E + 0x79, 1),
        "$3xx": (0x341, 0x342, EFFECT_FM + 2, 4),
        "$4xx": (0x4A0, 0x4A1, EFFECT_PSG + 2, 4),
    }
    for g in "uej":
        lab, _z80, call, restart = sound_calls(g)
        for name, (first, second, at, size) in classes.items():
            out = []
            for level in (0x30, 0x40, 0x50):
                restart()
                call(0x1A8004, 0x400000 | first)
                held = lab.w[at : at + size]
                call(0x1A8004, level << 16 | second)
                d0, now = lab.l.lab_d0(), lab.w[at : at + size]
                out.append(
                    f"${level:X}: D0 {d0:X}, {'first' if now == held else 'new'}"
                )
            restart()
            call(0x1A8004, 0x400000 | first)
            lab.poke(0xF505, 0)
            lab.poke(0xF52A, 4)
            lab.poke(0xF790, *(0x300000 | second).to_bytes(4, "big"), *[0] * 28)
            sends = 0
            while lab.q(0xF790) and sends < 9:
                call(0x41C8 if g == "j" else 0x32B2)
                sends += 1
            print(g, name, "over $40:", "; ".join(out), "| queued at $30: sends", sends)


ALL = [
    rom,
    regions,
    setup,
    seed,
    inputs,
    twice,
    cont,
    difficulty,
    early_end,
    pause,
    gauge,
]
ALL += [
    objects,
    maps,
    flags,
    queue,
    priority,
    reset,
    openings,
    starts,
    stage_select,
    fields,
    lives,
    enemies,
    ways,
    ends,
    judge,
    driver,
    channels,
    effects,
    commands,
    sound_test,
    stars,
    ranges,
    scene_ends,
    countdown,
    readers,
]
for claim in ALL:
    if not sys.argv[1:] or claim.__name__ in sys.argv[1:]:
        print("==", claim.__name__, flush=True)
        claim()
