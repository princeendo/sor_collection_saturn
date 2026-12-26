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
    """Which button takes "CONTINUE" (state $5E), and the continues at first."""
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
        lab.run("150:- 4:A")
        seen = [(0, lab.h(0xF616))]
        for _ in range(900):
            lab.run("1:-")
            now = lab.h(0xF616)
            if now != seen[-1][1]:
                seen.append((lab.f, now))
        print(g, [(b[0] - a[0], b[1]) for a, b in itertools.pairwise(seen)][:14])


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
                while lab.h(0xFB00) != 0x0E and lab.f < start + 6000:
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
    while lab.h(0xFB00) != 0x0E and lab.f < start + 6000:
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


def channels():
    """Which channel each song and effect reaches, by the log of what is written."""
    for g in "uej":
        lab, z80, call, restart = sound_calls(g)
        noisy = []
        for n in range(1, 0x24):
            restart()
            call(0x1A8004, 0x100 + n)
            keys, writes = collections.Counter(), []
            for _ in range(1500):
                call(0x1A8000)
                for _t, command, data in block(z80) if z80[4] else ():
                    if command == 0:  # register $28: 0, 1, 2, 4, 5, 6
                        keys[(data[0] & 3) + 1 + 3 * (data[0] >> 2 & 1)] += 1
                z80[4] = 0
                writes += lab.snd()
            psg = psg_writes(writes)
            noisy += [n] if {"noise", "noise heard"} & set(psg) else []
            heard = [p for p in PSG if p + " heard" in psg]
            print(g, f"$1{n:02X}: FM channels", sorted(keys), "PSG heard", heard)
        print(g, "songs that use the noise channel, 1,500 ticks:", noisy)
        for n in (0x4A0, 0x4A1, 0x4A4, 0x4A5):
            restart()
            call(0x1A8004, 0x300000 | n)
            writes = []
            for _ in range(300):
                call(0x1A8000)
                z80[4] = 0
                writes += lab.snd()
            first = " ".join(f"{b:02X}" for p, b in writes[:6] if p == 4)
            print(g, f"${n:X}: {len(writes)} writes, {first}...", psg_writes(writes))
        for n in (0x341, 0x4A0):  # over song $105
            restart()
            call(0x1A8004, 0x105)
            for tick in range(490):
                if tick == 400:
                    call(0x1A8004, 0x300000 | n)
                call(0x1A8000)
                if tick == 399:
                    lab.snd()
                if tick >= 400 and tick % 10 == 0:
                    keep = [t for t, c, _d in block(z80) if c < 2] if z80[4] else []
                    tones = psg_writes(lab.snd())
                    if tick < 440:
                        fm3 = "effect" if 6 in keep and 3 not in keep else "music"
                        print(g, f"${n:X} over $105, tick {tick - 400}:", end=" ")
                        print("FM channel 3 has the", fm3, "| PSG", tones)
                z80[4] = 0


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
            for left in (0, 3):
                lab = boot(g, two=two)
                for a in (0xDF00, 0xE000)[: 1 + two]:
                    lab.poke(a + 0x8A, 0, 0)
                    lab.poke(a + 0xA0, 0, left)
                while lab.h(0xDF00) < 0x5A or lab.h(0xE000) < 0x5A:
                    for a in (0xDF00, 0xE000):
                        lab.poke(a + 0x6C, min(lab.b(a + 0x6C), 1))
                    lab.run("10:R/R 10:-")
                watch(f"loss, {1 + two} players, {left} continues", lab)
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
        lab.poke(0x8823, 1)
        start = lab.f
        while not lab.h(0xFB02):
            lab.run("1:-")
        print(g, "no choice: after", lab.f - start, "frames on to 4.", lab.h(0xFB02))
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


ALL = [rom, regions, setup, seed, inputs, twice, cont, difficulty, pause, gauge]
ALL += [
    objects,
    maps,
    flags,
    queue,
    reset,
    openings,
    starts,
    stage_select,
    fields,
    lives,
    enemies,
    ways,
    judge,
    driver,
    channels,
    sound_test,
    stars,
    scene_ends,
    countdown,
    readers,
]
for claim in ALL:
    if not sys.argv[1:] or claim.__name__ in sys.argv[1:]:
        print("==", claim.__name__, flush=True)
        claim()
