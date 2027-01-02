"""M4.1e: what *SoR3* loads from the cartridge, by place in the game, and if it fits.

    OUT=/new/folder ./invenv.sh python -m tools.pack.sor3_budget [STEP ...]

`record` builds sor3_budget.c and runs the 22 games of M4.1c and, apart from them, every
section, scene and screen asked for by writing work RAM ("asked for"). `sound` asks the
sound driver alone for every song and effect, and notes what it reads. `spans` reads
what they left in OUT and the three cartridges, and notes the packs' spans there.
`searches` plays the 22 games once more and counts how often a read leaves the span of
the read before. A place's packs have what the runs of any of the three editions used
there, as far as the cartridge has the same bytes (lent()), and the kinds that the
section's own lists name (listed()). `report` reads it all and writes sor3_layout.json
and research/m4.1e-sor3-budget.json. Without a word: all five. It stops at a cartridge
or a route that is missing, a cartridge that is not the known one, a run that does not
end as expected, a step left out, a pack larger than its region, and when the record and
the layout do not agree (missing(), faults(), partition(), unheard(), STRAY and the
holes that animations() finds). Constants that other records measured are named with
their record.
"""

from __future__ import annotations

import hashlib
import json
import os
import random
import re
import struct
import subprocess
import sys
from array import array
from collections import Counter, defaultdict
from collections.abc import Iterable, Iterator, Mapping, Sequence
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, replace
from itertools import permutations
from pathlib import Path
from threading import Event
from typing import Any, NamedTuple

from tools.decomp.callgraph import Graph
from tools.decomp.editions import Alignment, Program
from tools.pack import enigma, nemesis, rom_catalog, sor3_code, spak
from tools.pack.sor2_census import fill_runs
from tools.pack.sor3_code import FIRST_KIND, LACKING, Code, Made

ROOT = Path(__file__).resolve().parents[2]
ROUTES = ROOT / "research/m4.1c-routes"
RECORDED = {
    "us": "1p-axel 1p-roo 1p-skate 2p attract battle join options shiva",
    "jp": "1p-axel 1p-roo 1p-sammy 2p ash-shiva attract battle join options",
    "eu": "1p-axel 2p attract late",
}
EDITIONS = {
    "us": ("ntsc-u", "streets-of-rage-3-usa.md"),
    "jp": ("ntsc-j", "bare-knuckle-3-japan.md"),
    "eu": ("pal", "streets-of-rage-3-europe.md"),
}
SHA256 = {
    "us": rom_catalog.SOR3_USA,
    "jp": rom_catalog.SOR3_JP,
    "eu": rom_catalog.SOR3_EU,
}
# Asked-for runs in which the 68000 faults: the game never enters 6.0 (M4.1a).
FAULTS = {(e, f"play-6.0-{pair}") for e in ("us", "eu") for pair in "6A"}
STEPS = ("record", "sound", "spans", "searches", "report")
SECTIONS = (3, 3, 3, 3, 8, 8, 5, 4)
MENU = "250:- 6:S 114:- 6:S 114:- 6:S 114:- 6:S 114:- 60:-"  # 790 frames
POKE = 791
CONTINUE = 2400  # the frame of the second poke, in the runs with "CONTINUE"
SCREENS = [*range(0x02, 0x0C, 2), *range(0x10, 0x20, 2), *range(0x24, 0x30, 2)]
SCREENS += [*range(0x34, 0x48, 2)]


def build(out: Path) -> None:
    core = ROOT / "tools/host_ref/mdrt"
    parts = [
        str(core / f"{n}.c")
        for n in ["m68k", "md_bus", "md_vdp", "md_render", "md_dac"]
    ]
    flags = "-std=c11 -Wall -Wextra -Werror -O2 -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN"
    for name, others in (("budget", parts), ("budget_sound", parts[:1])):
        source = str(ROOT / f"tools/pack/sor3_{name}.c")
        command = ["clang", *flags.split(), f"-I{core}", source, *others]
        subprocess.run([*command, "-o", str(out / name)], check=True)


def presses(frames: int, buttons: str, seed: int) -> str:
    """From power-on past the menu, then buttons by chance."""
    chance, kinds = random.Random(seed), buttons.split()
    spans = (
        f"8:{chance.choice(kinds)}/{chance.choice(kinds)}" for _ in range(frames // 8)
    )
    return f"{MENU} {' '.join(spans)}"


def pokes(edition: str) -> Iterator[tuple[str, list[str], str]]:
    """Places asked for by writing work RAM, not reached by play: name, options, words.
    Every section with each of the seven players, every scene and screen (as M4.1b did),
    a battle in each of its ten arenas."""

    def poke(*words: tuple[int, int]) -> str:
        return " ".join(f"{POKE} {a:X} {v:X}" for a, v in words)

    fight = presses(3000, "R R RB B A U D RC", 4).split()
    fists = fight[len(MENU.split()) :]
    for one, two in ((6, 8), (0xA, 4), (0xC, 2)):
        for stage, n in enumerate(SECTIONS):
            for section in range(n):
                at = poke(
                    *((0xFB04, stage), (0xFB02, section), (0xFB00, 0x0C)),
                    *((0xFF18, one), (0xFF1A, two), (0xDF0C, one), (0xE00C, two)),
                    *((0xDF00, 0x58), (0xE000, 0x58), (0xFB06, 0)),
                )
                yield f"play-{stage}.{section}-{one:X}", ["--hold-life", *fight], at
    # Ash and Roo; then both are at "CONTINUE", say no and yes again, and choose others:
    # by the section a different pair.
    for turn, (stage, section) in enumerate(
        (stage, x) for stage, n in enumerate(SECTIONS) for x in range(n)
    ):
        at = poke(
            *((0xFB04, stage), (0xFB02, section), (0xFB00, 0x0C)),
            *((0xFF18, 0), (0xFF1A, 0xC), (0xDF0C, 0), (0xE00C, 0xC)),
            *((0xDF00, 0x58), (0xE000, 0x58), (0xFB06, 0)),
            *((0x88EE, 1), (0x88F0, 0x100), (0xFB0C, 0x101)),
        )
        for player in (0xDF00, 0xE000):
            asked = (0, 0x5E), (0x68, 0), (0xA0, 3), (0xF4, 1800)
            at += "".join(f" {CONTINUE} {player + a:X} {v:X}" for a, v in asked)
        moves = "20:- 4:D/D 20:- 4:D/D 20:- 6:C/C 60:- " + "4:R/L 26:- " * (turn % 7)
        half = len(fight) - len(fists) + (CONTINUE - POKE) // 8
        script = [*fight[:half], *f"{moves}6:C/C 60:-".split()]
        name = f"play-{stage}.{section}-continue"
        yield name, ["--hold-life", *script, *fists[:150]], at
    slow = presses(6000, "- " * 19 + "S", 5).split()
    for flags in (0, 1):  # $FF88F1 and $FF88F2: which ending
        for scene in range(14 if edition == "jp" else 15):  # Japan has no scene $E
            words = (0x88EC, scene), (0x88F0, flags), (0x88F2, flags << 8)
            yield f"scene-{scene}-{flags}", slow, poke(*words, (0xFB00, 0x24))
    menus = presses(6000, "- - - U D L R C A B S", 6).split()
    for mode in SCREENS:
        for label, script in (("slow", slow), ("menus", menus)):
            yield f"mode-{mode:02X}-{label}", script, poke((0xFB00, mode))
    # The character select with Roo's flag ($FF88EF) and the one for two of a kind
    # ($FF88F0): both players move so many steps, wait, and choose. $FFFB0C and $FFFB0D,
    # Ash's and Shiva's flags at "CONTINUE", are set to show that they do nothing here.
    given = (0x88EE, 1), (0x88F0, 0x100), (0xFB0C, 0x101), (0xFF1A, 8)
    for steps in range(5):
        moves = f"200:- {'4:R/R 26:- ' * steps}600:- 6:C/C 300:-"
        yield (
            f"select-{steps}",
            [*MENU.split(), *moves.split()],
            poke(*given, (0xFB00, 0x14)),
        )
    # The same with the flag of a battle: then the arena is chosen.
    battle = (0x88EE, 0x101), (0x88F0, 0x100), (0xFF1A, 8)
    for arena in range(10):
        moves = f"200:- {'4:R/R 26:- ' * (arena % 5)}60:- 6:C/C 120:- "
        moves += "4:R 26:- " * arena + "6:C 60:-"
        script = [*MENU.split(), *moves.split(), *fists]
        yield f"battle-{arena}", script, poke(*battle, (0xFB00, 0x14))
    # The attract mode's six demos, in a row; its route ends before the sixth.
    yield "attract", ["45000:-"], ""


def routes(edition: str) -> Iterator[tuple[str, list[str], str]]:
    for name in RECORDED[edition].split():
        path = ROUTES / f"{edition}-{name}.txt"
        if not path.is_file():
            raise SystemExit(f"{path}: this route is missing")
        found = re.search(r"^# options: (.*)$", path.read_text(), re.M)
        assert found, path
        options = found[1].split()[:-1]  # the last is the console
        yield path.stem, ["--script", str(path), *options], ""


def cartridges(folder: Path) -> None:
    for edition, (_, name) in EDITIONS.items():
        path = folder / name
        if not path.is_file():
            raise SystemExit(f"{path}: this cartridge is missing")
        if hashlib.sha256(path.read_bytes()).hexdigest() != SHA256[edition]:
            raise SystemExit(f"{path}: not the known cartridge (SHA-256)")


def listen(out: Path) -> None:
    """Every song and effect alone, and then the six commands, on the driver alone:
    what the 68000 reads, a line for each run. The USA's cartridge: edition() stops
    when another has other bytes there."""
    cart = ROOT / "local/inputs" / EDITIONS["us"][1]
    used = [n for n, _ in entries(cart.read_bytes())]
    songs = [n for n in used if n < FIRST_EFFECT]
    # As research/m4.1d-probes/features.py: $11E loops late, $4xx are the PSG's.
    jobs = [(n, 52_000 if n == 0x1E else 30_000, f"60:{0x100 + n:X}") for n in songs]
    jobs += [
        (n, 3_000, f"60:{(0x400 if n >= 0xA0 else 0x300) + n:X}")
        for n in used
        if n >= FIRST_EFFECT
    ]
    commands = "60:101 300:340 300:4A0 310:0 400:2 500:3 800:4 1100:5 1200:102 1300:1"

    def heard(job: tuple[int, int, str]) -> str:
        n, frames, asked = job
        command = [str(out / "budget_sound"), str(cart), str(frames), "/dev/null"]
        done = subprocess.run(
            [*command, *asked.split()], capture_output=True, text=True, check=True
        )
        read = [x.split()[1:] for x in done.stdout.splitlines() if x[:5] == "read "]
        return " ".join([str(n), *(f"{a}+{length}" for a, length in read)])

    with ThreadPoolExecutor(3) as pool:
        lines = list(pool.map(heard, [*jobs, (-1, 3_000, commands)]))
    (out / "sound.txt").write_text("\n".join(lines) + "\n")


def carried(spans: Iterable[Span], twin: Sequence[int]) -> list[Span]:
    """Where these bytes are in the other edition; what it lacks is left out."""
    return merge((y, y + 1) for a, b in spans for y in twin[a:b] if y >= 0)


def as_expected(edition: str, name: str, status: int, line: str) -> bool:
    """Whether a run ended with its last line, and a fault only where one is known."""
    fault = int((edition, name) in FAULTS)
    return status == fault and f"faulted={fault}" in line


def record(out: Path, edition: str, what: str, stop: Event) -> None:
    """Run every route or poke of an edition, one after the other, into one record. It
    gets its name when all have ended as expected. What was made from an older one
    goes."""
    region, rom = EDITIONS[edition]
    record = out / f"{edition}.{what}"
    part = out / f"{edition}.{what}.part"
    folder = out / f"{edition}.{what}.dir"
    old = [record, part, out / f"{edition}.searches"]
    old = [Path(f"{x}{end}") for x in old for end in ("", ".txt")]
    if what != "searches":
        old.append(out / f"{edition}.spans")
    for path in (*old, Path(f"{record}.log")):
        path.unlink(missing_ok=True)
    env = {k: v for k, v in os.environ.items() if not k.startswith("BUDGET_")}
    env |= {"BUDGET_OUT": str(part)} | (
        {"BUDGET_JAPAN": "1"} if edition == "jp" else {}
    )
    if what == "searches":
        env["BUDGET_SPANS"] = str(out / f"{edition}.spans")
    jobs = pokes(edition) if what == "pokes" else routes(edition)
    for name, arguments, words in jobs:
        if stop.is_set():  # another edition's run failed
            return
        subprocess.run(["rm", "-rf", str(folder)], check=True)
        spans = [a for a in arguments if re.match(r"\d+:", a)]
        options = [a for a in arguments if a not in spans]
        command = [str(out / "budget"), "--no-ppm", "--timing", "exact", *options]
        if "--lag-free" not in options:
            command.append("--lag-free")
        command += [region, str(ROOT / "local/inputs" / rom), str(folder), *spans]
        done = subprocess.run(
            command,
            env=env | {"BUDGET_NAME": name, "BUDGET_POKE": words},
            capture_output=True,
            text=True,
        )
        lines = [x for x in done.stdout.splitlines() if x.startswith("mdrt")]
        line = lines[-1] if lines else done.stderr.strip()
        with Path(f"{record}.log").open("a") as log:
            log.write(f"{name} {line}\n")
        if not as_expected(edition, name, done.returncode, line):
            stop.set()
            raise SystemExit(
                f"{edition} {what}: run {name} ended with {done.returncode}: {line}"
            )
    part.rename(record)
    Path(f"{part}.txt").rename(f"{record}.txt")


# ------------------------------------------------------------------ reading the record

Span = tuple[int, int]  # start, end
Stream = tuple[str, int]  # "nem" or "eni", address
SECTOR = 2048
PLACE = [f"{s}.{x}" for s, n in enumerate(SECTIONS) for x in range(n)]
DEMOS = [f"demo {x}" for x in ("0.0", "0.2", "1.1", "1.2", "2.1", "4.0")]
PLACE += DEMOS
PLACE += [*(f"mode {4 * i:02X}" for i in range(19)), "demo start"]
IN_PLAY = 37  # the sections come first; a battle counts as the section of its arena
SCREEN = PLACE.index("mode 00")  # from here on no player's pack is there
ANY = set(range(len(PLACE)))
# Places without packs: the game's own order never enters them (M4.1a).
LEFT_OUT = ("6.0", "7.0")
PACKED = ANY - {PLACE.index(x) for x in LEFT_OUT}
BOOT = SCREEN  # reads the whole cartridge for its checksum
PLAYERS = {0: "Ash", 2: "Shiva", 4: "Zan", 6: "Axel", 8: "Blaze", 0xA: "Skate"}
PLAYERS[0xC] = "Roo"
PICTURES = {"us": 0x1D4A, "eu": 0x1D4A, "jp": 0x2D1C}  # animation bases by kind * 2
PROGRAM = 0x50000  # code and its tables lie below
# The sound's part: the driver, the Z80's program, the table of requests; then the songs
# and the effects. NUMBERS, read in the driver's code (M4.1d, 2): the carriers of an
# algorithm; volumes, pitches, periods and envelopes. The rest between its code is not
# data for C: jump tables, a name, 6 B of dead code (JUMP_TABLES bytes).
SOUND = 0x1A8000, 0x200000
NUMBERS = [(0x1A9084, 0x1A908C), (0x1A9EFA, 0x1A9FAE)]
JUMP_TABLES = 288
Z80 = 0x1A9FAE
REQUESTS = 0x1AA6E4
FIRST_EFFECT = 0x40
# Levels of the "instrument" at address 0, which is what a track has after the driver's
# start. $100, $102, $103, $105 and $10B read them when no other song came before.
NO_INSTRUMENT = 4, 8
BANKS = 0x1D0000  # the samples


# The object lists of the sections: a table with a row for each stage, a long for each
# section, and there four pointers, to waves, start list, items and scenery; a word,
# streams of tiles with their VRAM addresses and a palette list. 5.0 has eight rows of
# its own, by floor and by half (the code: $048CD4, $049014, $0495EA, $049832), and for
# each of the four floors a list of tiles and one of tile maps ($03D478, $03D418).
LISTS = 0x22A800


class At(NamedTuple):
    """Where an edition has the rows of 5.0's floors, its tables of tiles and maps, the
    weapons in containers (the code: $012316) and the name tiles."""

    floors: int
    maps: int
    weapons: int
    names: int


AT = {
    "us": At(0x22AFE4, 0x2B45E2, 0x12384, 0x23CC62),
    "jp": At(0x22B014, 0x2B48E8, 0x124A4, 0x23C9AC),
}
AT["eu"] = AT["us"]
CONTROL = {0xFFFB: 4, 0xFFFC: 6, 0xFFFD: 8}  # bytes of a wave's entries without object

# Kinds that lists and code give by a number of their own.
DRAWS = {4: 0x58, 5: 0x5A, 6: 0x58}  # by $E and $10, as the entry's first action
CONTAINERS = range(0x6A, 0x84, 2)
# A container's number: 1 to $32 are kinds, by a table; $34 the weapon for who opens
# it; the others one by chance (the code: $0122BC).
KINDS_IN = 0x89  # that table, after the weapons
LAST_KIND, OF_THE_PLAYER = 0x32, 0x34
BY_CHANCE = {0x4E, 0x50, 0x52, 0x54, 0x56}
# The status bar's names, 128 B each, by the number that a list or the code gives: the
# empty one, the players'; $3F, which a kind draws that kind $34 has beside it. The
# first 128 B after their table are sent for an object out of a container ($00420E).
NAME = 128
NAMES = {0, 1, 2, 3, 4, 5, 6, 0x11}
NAMES_MADE = {0x34: {0x3F}}
# Streams that a kind's code unpacks in play, by a condition that no run met at this
# place, though one met it at 4.7 ($01D3F0): it is not known if 6.2 ever does.
MAYBE = {
    "us": {"6.2": [("nem", 0x17EB3C), ("nem", 0x1A092E)]},
    "jp": {"6.2": [("nem", 0x17EBC6), ("nem", 0x1A09B8)]},
}
MAYBE["eu"] = MAYBE["us"]
# The result of a battle, mode $40: Japan has a text for each pair of the five players,
# won or lost ($007B0E), 84 letters of two bytes. Its base (offsets of the letters at
# +8, of the table of texts at +$A), the first text's number, and how many.
RESULT = {"jp": ("mode 40", 0x245C82, 0xAB, 50, 84)}
# All texts, and after them the table of their addresses.
TEXTS = {
    "us": (0x246258, 0x24A96C + 4 * 231),
    "jp": (0x245FAC, 0x24AB66 + 4 * 222),
}
TEXTS["eu"] = TEXTS["us"]
# Palettes for a step of the attract mode that no run reached ($0147FC).
LATE_STEP = {"jp": ("mode 08", 0x2F8234, 0x2F83B4)}


class Lists(NamedTuple):
    """What the lists of a section name, and the bytes of the lists."""

    kinds: set[int]
    streams: set[Stream]  # of the set-up
    later: set[Stream]  # of 5.0's other floors, unpacked in play
    spans: list[Span]  # the lists, and the table of the name tiles
    names: list[Span]  # the tiles, sent by DMA


def battle_texts(
    rom: bytes, base: int, first: int, many: int, letters: int
) -> list[Span]:
    """The texts of RESULT, their addresses in the table, and the letters' pictures."""
    pictures, table = (base + word(rom, base + i) for i in (8, 10))
    out = [(table + 4 * first, table + 4 * (first + many))]
    for n in range(first, first + many):
        text = int.from_bytes(rom[table + 4 * n : table + 4 * n + 4], "big")
        out.append((text, text + 2 * letters))
        for i in range(letters):
            at = pictures + 32 * word(rom, text + 2 * i)
            out.append((at, at + 32))
    return merge(out)


def listed(
    rom: bytes, where: At, stage: int, section: int, code: Made, marks: Made
) -> Lists:
    """`code`: the kinds that the program writes to an object, `marks`: the names."""
    label = f"{stage}.{section}"
    out = Lists(set(), set(), set(), [(where.names, where.names + NAME)], [])
    floors, maps, names = where.floors, where.maps, {*NAMES}

    def walked(a: int, b: int) -> int:
        out.spans.append((a, b))
        return b

    def long(at: int) -> int:
        return int.from_bytes(rom[at : at + 4], "big")

    def palettes(at: int) -> None:
        """Words, the last one odd. A negative address is none."""
        if at < len(rom):
            end = at
            while not word(rom, end) & 1:
                end += 2
            walked(at, end + 2)

    def enemy(at: int) -> None:
        kind, action = 2 * rom[at + 5], rom[at + 11]
        out.kinds.add(kind)
        names.add(rom[at + 6])
        if kind in (0xE, 0x10) and action in DRAWS:
            out.kinds.add(DRAWS[action])

    def contents(number: int) -> set[int]:
        """Of a container. First weapon: if it is the best for who opens it."""
        if number == OF_THE_PLAYER:
            pair = where.weapons + 2 * (sum(SECTIONS[:stage]) + section)
            return {*rom[pair : pair + 2], 0x56}
        if number > LAST_KIND:
            return BY_CHANCE
        return {rom[where.weapons + KINDS_IN + number]} if number else set()

    def wave(at: int) -> int:
        start, left = at, word(rom, at)
        at += 2
        while left and word(rom, at) != 0xFFFE:
            if word(rom, at) not in CONTROL:
                enemy(at)
            elif word(rom, at) == 0xFFFC:
                palettes(long(at + 2))
            at += CONTROL.get(word(rom, at), 26)
            left -= 1
        walked(start, at + 2 * bool(left))
        return at

    def items(at: int) -> int | None:
        """One group. The list may end before its count is up (Japan, 3.2)."""
        start, left = at, word(rom, at)
        at += 2
        if left == 0xFFFF:
            walked(start, at)
            return None
        while left and word(rom, at) != 0xFFFF:
            out.kinds.add(word(rom, at))
            if word(rom, at) in CONTAINERS:
                out.kinds.update(contents(rom[at + 6] & 0x7F))
            at += 10
            left -= 1
        walked(start, at + 2 * bool(left))
        return at

    def sources(at: int, step: int) -> set[int]:
        """A count less one; then each time an address in RAM or VRAM and a stream."""
        count = word(rom, at) + 1
        walked(at, at + 2 + step * count)
        return {long(at + 6 + step * i) for i in range(count)}

    of_stage = LISTS + 2 * stage
    at_row = of_stage + word(rom, of_stage) + 4 * section
    row = long(at_row)
    lists = [[long(row + 4 * i) for i in range(4)]]
    walked(of_stage, of_stage + 2)
    walked(at_row, at_row + 4)
    at = row + 18
    while word(rom, at) < 0x8000:
        out.streams.add(("nem", long(at)))
        at += 8
    palettes(long(at + 2))
    # The palette list's place holds only a word if there is none.
    walked(row, at + (4 if word(rom, at + 2) >= 0x8000 else 6))
    if five := (stage, section) == (5, 0):
        rows = [floors + 26 * i for i in range(8)]
        lists = [[long(at + i) for i in (0, 4, 12, 8)] for at in rows]
        walked(floors, floors + 26 * 8)
        for at in rows:
            out.later.add(("nem", long(at + 16)))
            palettes(long(at + 22))
        for floor in range(4):
            tiles, plan = (
                maps + word(rom, maps + i + 2 * floor) - 0x10000 for i in (12, 22)
            )
            # The last is the floor that the section begins with.
            to = out.streams if floor == 3 else out.later
            to.update(("nem", x) for x in sources(tiles, 8))
            to.update(("eni", x) for x in sources(plan, 10))
        out.later.difference_update(out.streams)
    for waves, first, more, scenery in lists:
        start = waves
        while word(rom, waves) != 0xFFFF:
            if five:
                waves = wave(waves)
            else:
                wave(long(waves))
                waves += 4
        walked(start, waves + 2)
        count = word(rom, first)
        count = 0 if count == 0xFFFF else count
        for i in range(count):
            enemy(first + 2 + 26 * i)
        walked(first, first + 2 + 26 * count)
        group: int | None = more
        while group is not None:
            group = items(group)
        items(scenery)
    made = out.kinds | code.common | code.sections.get(label, set())
    out.kinds.update(k for k in sor3_code.spread(made, code.kinds) if k >= FIRST_KIND)
    names |= marks.common | marks.sections.get(label, set())
    for kind in out.kinds:
        names |= NAMES_MADE.get(kind, set()) | marks.kinds.get(kind, set())
    out.names.append((where.names + NAME, where.names + 2 * NAME))
    for number in names:
        tiles = where.names + word(rom, where.names + 2 * number)
        out.names.append((tiles, tiles + NAME))
    return out


def merge(spans: Iterable[Span]) -> list[Span]:
    out: list[Span] = []
    for a, b in sorted(spans):
        if out and a <= out[-1][1]:
            out[-1] = out[-1][0], max(out[-1][1], b)
        else:
            out.append((a, b))
    return out


def size(spans: Iterable[Span]) -> int:
    return sum(b - a for a, b in merge(spans))


def inside(spans: Iterable[Span], a: int, b: int) -> bool:
    """Of merged spans."""
    return any(x <= a and b <= y for x, y in spans)


def sectors(n: int) -> int:
    return -(-n // SECTOR) * SECTOR


def word(rom: bytes, at: int) -> int:
    return int.from_bytes(rom[at : at + 2], "big")


@dataclass
class Animations:
    """One table of pictures, with every byte it leads to."""

    kinds: list[int]
    pictures: int
    data: list[Span]  # table, frames, metasprites
    art: list[Span]  # only for kinds whose art goes to VRAM by DMA, frame by frame


def picture(rom: bytes, at: int) -> tuple[int, list[tuple[int, int | None]]] | None:
    """Its length and its frames (metasprite, art), or None where there is none.
    A frame has 8 bytes, or 14 with the VDP's source registers (the code: $001A98);
    one picture can have both (kind $40's twelfth)."""
    n = word(rom, at)
    if not 0 < n < 200 or at & 1:
        return None
    frames: list[tuple[int, int | None]] = []
    x = at + 2
    for _ in range(n):
        sprite = int.from_bytes(rom[x + 2 : x + 6], "big") & ~1
        if not 0x100000 <= sprite < len(rom) or word(rom, sprite) >= 80:
            return None
        art = None
        if rom[x + 8 : x + 14 : 2] == b"\x95\x96\x97":
            art = (rom[x + 13] & 0x7F) << 17 | rom[x + 11] << 9 | rom[x + 9] << 1
        frames.append((sprite, art))
        x += 8 if art is None else 14
    return x - at, frames


def animations(rom: bytes, table: int, count: int = 153) -> list[Animations]:
    """Every kind's, read from the cartridge as $001A98 to $001D38 do."""
    cells = rom[table - 16 : table]  # of a sprite's size
    bases = defaultdict(list)
    for k in range(count):
        base = int.from_bytes(rom[table + 4 * k : table + 4 * k + 4], "big")
        if base:
            bases[base].append(2 * k)
    out = []
    for base, kinds in sorted(bases.items()):
        end = min([b for b in bases if b > base], default=len(rom))
        at, data, art, n, refused = base, [], [], 0, 0
        while at < end:
            to = at + (word(rom, at) ^ 0x8000) - 0x8000  # some lie before the table
            if to > at:
                end = min(end, to)
            found = picture(rom, to) if 0x100000 <= to < len(rom) else None
            at += 2
            if found is None:
                refused = at - 2
                continue
            if refused:  # after the last picture other data may follow, not before
                raise ValueError(f"kind {kinds[0]:X}: no picture at {refused:06X}")
            n += 1
            data += [(at - 2, at), (to, to + found[0])]
            for sprite, source in found[1]:
                pieces = word(rom, sprite) + 1
                data.append((sprite, sprite + 6 + 5 * pieces))
                if source is not None and source < len(rom):  # or it is in work RAM
                    tiles = cells[rom[sprite + 7]] + rom[sprite + 9]
                    art.append((source, source + 32 * tiles))
        if n:
            out.append(Animations(kinds, n, merge(data), merge(art)))
    return out


@dataclass
class Use:
    run: str
    kind: str  # nem eni dma
    place: int
    source: int
    length: int
    in_play: bool
    players: tuple[int, int]


def uses(lines: Iterable[str]) -> Iterator[Use]:
    run = ""
    for line in lines:
        f = line.split()
        if f[0] == "run":
            run = f[1]
        elif f[0] in ("nem", "que", "eni", "dma"):
            both = int(f[9], 16)
            kind = "nem" if f[0] == "que" else f[0]
            yield Use(
                *(run, kind, int(f[1]), int(f[2], 16), int(f[4], 16)),
                *(int(f[6]) > 0, (both >> 16, both & 0xFFFF)),
            )


def plane(path: Path) -> array[int]:
    """Where each byte was read as data: a bit for each place."""
    words = array("Q")
    words.frombytes(path.read_bytes())
    return words


def spans_of(plane: Iterable[int], mask: int) -> list[Span]:
    out, start = [], None
    at = -1
    for at, value in enumerate(plane):
        if value & mask:
            start = at if start is None else start
        elif start is not None:
            out.append((start, at))
            start = None
    return out if start is None else [*out, (start, at + 1)]


def without(spans: Iterable[Span], taken: list[Span]) -> list[Span]:
    """Both merged."""
    out = []
    for a, b in spans:
        for x, y in taken:
            if y <= a or x >= b:
                continue
            if x > a:
                out.append((a, x))
            a = max(a, y)
        if a < b:
            out.append((a, b))
    return out


def unpacked(rom: bytes, stream: Stream) -> tuple[int, int] | None:
    """Packed and unpacked size; None: no stream there."""
    try:
        data, n = (nemesis if stream[0] == "nem" else enigma).unpack(rom, stream[1])
    except (ValueError, IndexError):
        return None
    return n, len(data)


# ------------------------------------------------------------------------ the budget

# Low WRAM, up to the stream's ring: two slots for players, the core (the program's
# tables and the sound's, without the songs), the section. A slot takes the largest
# player, a section what is left. In Synthesized the songs lie in the ring.
SLOT = 107 * SECTOR
CORE = 48 * SECTOR
RING = 64 * SECTOR  # SAT_LOW_STREAM_SIZE
REGIONS = {"player 1": 0x00200000, "player 2": 0x00200000 + SLOT}
REGIONS["core"] = REGIONS["player 2"] + SLOT
REGIONS["section"] = REGIONS["core"] + CORE
REGIONS["end"] = REGIONS["songs"] = 0x002CF000
ROOM = REGIONS["end"] - REGIONS["section"]
# The last part of the section's region: four slots of 4 KiB for what no pack has, which
# the program then reads from the disc (the record, section 8).
LATE = 4 * 2 * SECTOR
REGIONS["late"] = REGIONS["end"] - LATE
HIGH = 0x060F8000 - 0x06004000  # High WRAM up to the limit of __end
# From the images of kit SOR1-M33E, by the owner of each symbol (the record, section 6).
WORK = 323_936  # SoR2's use of it without its image and core pack
REST = 107_280  # of SoR2's image: what is neither its game nor its sound driver
RATE = 8.56  # B of C per 68000 instruction of the game: SoR2's; SoR1's is 8.43
DRIVER = round(4.73 * 1_981)  # the sound driver's C, at SoR1's rate; SoR2's is 4.03
# Instructions of the game, dead ones too: the USA's; every edition's.
CODE = {"one": 58_246, "all": 61_666}
SCREEN_CODE = 6_038  # of them only screens need
BANK = 352 * 1024  # Sound RAM for effects in Streamed
NOISE = 57_337
SAMPLES = {"us": 320_978, "jp": 344_304, "eu": 320_978}  # all 44, 8 bits (M4.1d, 4)
SONGS = 130.0  # MiB of SoR3's streams (M4.1d, 6)
SHELF = 95_527 * SECTOR  # the disc of kit SOR1-M33E, with SoR1 and SoR2 on it
FILL = 50  # SH-2 cycles more for a cache line from Low WRAM: 63 for 13 (M2.2c, 3 D)
FRAME = 26_874_000 // 60  # SH-2 cycles in a frame

# What the packer's author must know of sor3_layout.json.
NOTE = [
    "Generated by tools/pack/sor3_budget.py; see research/m4.1e-sor3-budget.md.",
    "ADDRESS+LENGTH is a span of the cartridge: address hexadecimal, length decimal.",
    "A place has what the runs of any of the three editions used there, as far as this "
    "cartridge has it; its own object lists, whole, with every kind and stream that "
    "they name; and in data the bytes between two spans up to 256 B apart, if they "
    "belong to no kind. A battle counts as the section whose arena it uses.",
    "nem, eni, in_play, enigma_index0: addresses of streams, hexadecimal.",
    "A place has a pack for its streams of set-up (nem and eni without in_play), one "
    "for those of in_play, and one for all that is uncompressed: other_art, data, and "
    "its kinds' art and animations (animations_of: the animations alone). Streams and "
    "uncompressed spans never share a pack. Join spans that overlap. The set-up's "
    "streams lie last in the region, so that what they free is in one piece.",
    "2.2 does not fit at once: its data is a pack of its own, read with the set-up's "
    "streams; the other two are read after the set-up.",
    "The core has the sound driver's tables, its table of requests and its effects "
    "too, for both audio modes. songs is a pack of its own, for Synthesized alone: it "
    "is read whole into the stream's ring (128 KiB), after the stream has stopped. "
    "These bytes are the same in the three editions.",
    "not_in_packs is what the program never asks a pack for: the vectors and the "
    "header; the sound driver's jump tables with its name and 6 B of dead code, and "
    "the Z80's program, which are C in the port; and the samples, which SFX.PAK has.",
    "No packs for the places of left_out: the game's own order never enters them "
    "(M4.1a). What only they use is in in_no_pack and streams_in_no_place, but for "
    "program code that they read as data, which is in code. These two lists are in no "
    "pack: whole_file has them.",
    "whole_file: US_ALL.PAK, JP_ALL.PAK and EU_ALL.PAK, for late reads of what no "
    "open pack has, in whole sectors, the last one filled up with $FF. The cartridge "
    "as it is, a byte at its address; then the streams' index, sorted: 3 B address "
    "and 3 B offset in the last part, big-endian, filled up with $FF; then every "
    "stream of the budget's list that unpacks, unpacked, behind 4 B with its unpacked "
    "and 4 B with its packed size, one after the other. late in low_wram is where the "
    "program reads it to, at the end of the section's region.",
]


@dataclass
class Section:
    """What a place needs in memory beside the players and the core, in bytes."""

    load: int  # streams unpacked while it is set up, unpacked, with their code tables
    play: int  # streams unpacked during play
    moving: int  # other art sent by DMA (weapons, water, signs)
    data: int  # plain data read there: object lists, palettes, block maps
    frames: int  # animation data of its kinds, players left out
    art: list[Span]  # DMA art of its kinds, players left out
    entries: tuple[int, int, int, int] = 0, 0, 0, 0  # load, play, data, all other

    def packs(self) -> list[int]:
        """Its packs: the set-up's streams, which can go once they are in VRAM and work
        RAM; the streams of play; what is uncompressed, an enemy's art too that a
        player's pack also holds. sor2_data.c looks for streams and for cartridge bytes
        in different packs, by their kind."""
        load, play, data, other = self.entries
        plain = self.moving + self.data + self.frames + size(merge(self.art))
        parts = (self.load, load), (self.play, play), (plain, data + other)
        return [filled(n, many) for n, many in parts]

    def taken(self, in_play: bool = False) -> int:
        """Its packs in whole sectors: all, or what is left after the set-up."""
        every = [sectors(n) for n in self.packs()]
        if sum(every) > ROOM:  # its data is a fourth pack
            steps = self.two_steps()
            return steps["in_play"] if in_play else steps["first"] + steps["second"]
        return sum(every[in_play:])

    def most(self) -> int:
        """The most it takes at one time, set-up or play."""
        if self.taken() <= ROOM:
            return self.taken()
        return max(self.two_steps()["first"], self.taken(in_play=True))

    def two_steps(self) -> dict[str, int]:
        """Of a place that does not fit at once, in whole sectors: what its set-up
        needs, what is read after it, and what is there in play. Four packs."""
        data, other = self.entries[2:]
        set_up, play, _ = self.packs()
        early = sectors(filled(self.data, data))
        rest = self.moving + self.frames + size(merge(self.art))
        late = sectors(filled(rest, other)) + sectors(play)
        return {
            "first": sectors(set_up) + early,
            "second": late,
            "in_play": early + late,
        }


def filled(contents: int, entries: int) -> int:
    """The bytes of a pack, for every pack here: a SPAK's header and entries, what is in
    it, and 3 bytes for each entry's alignment. Without contents there is no pack."""
    return contents and contents + spak.HEADER + (spak.ENTRY + 3) * entries


def whole(rom: int, streams: Sequence[int]) -> int:
    """The bytes of the file for late reads: the cartridge as it is, an index of 6 B a
    stream, and every stream unpacked behind 8 B with its two sizes. Whole sectors."""
    index = sectors(6 * len(streams))
    return sectors(rom) + index + sectors(sum(streams) + 8 * len(streams))


def pack(player: Animations) -> int:
    entries = len(merge(player.art)) + len(merge(player.data))
    return filled(size(player.art) + size(player.data), entries)


def worst(section: Section, players: Mapping[int, Animations]) -> tuple[int, int, int]:
    """The most a section takes with one or two players of any kind, in whole sectors,
    and which: a second player of the same kind uses the first one's pack."""
    return max(
        (
            sum(sectors(pack(players[k])) for k in {a, b}) + section.taken(),
            *(a, b),
        )
        for a in players
        for b in players
        if a <= b
    )


def followed(sections: Mapping[str, Section]) -> list[tuple[int, str, str]]:
    """What a section leaves free, in play, with another of its stage read ahead, beside
    the slots for late reads."""
    return sorted(
        (ROOM - LATE - a.taken(in_play=True) - b.taken(), one, two)
        for one, a in sections.items()
        for two, b in sections.items()
        if one != two and one[0] == two[0] and "." in one and "." in two
    )


def program_code(rom: bytes) -> list[Span]:
    graph = Graph(rom, "sor3")
    graph.build()
    return spans_of(graph.covered, 0xFF)


def core(code: list[Span]) -> list[Span]:
    """What is not code below $050000: tables, scripts, texts and hit boxes."""
    return without([(0x200, PROGRAM)], code)


def entries(rom: bytes) -> list[tuple[int, int]]:
    """The songs and effects of the table of requests: number, address."""
    table = struct.unpack_from(">256L", rom, REQUESTS)
    return [(n, REQUESTS + at) for n, at in enumerate(table) if at]


def sound(rom: bytes, code: list[Span]) -> dict[str, list[Span]]:
    """The sound's part of the cartridge, each byte once but for the fill between the
    last effect and the samples. A song or an effect ends where the next one starts."""
    end = REQUESTS + len(rom[REQUESTS:BANKS].rstrip(b"\xff"))
    starts = [at for _, at in entries(rom)]
    split = next(at for n, at in entries(rom) if n >= FIRST_EFFECT)
    if starts != sorted({*starts}) or starts[-1] >= end:
        raise SystemExit("the songs and effects are not in the order of their numbers")
    mine = without([(SOUND[0], Z80)], without([(SOUND[0], Z80)], code))
    out = {
        "driver": mine,
        "tables": NUMBERS,
        "jump tables": without([(SOUND[0], Z80)], merge([*mine, *NUMBERS])),
        "Z80": [(Z80, REQUESTS)],
        "requests": [(REQUESTS, REQUESTS + 1024)],
        "songs": [(starts[0], split)],
        "effects": [(split, end)],
        "samples": [(BANKS, SOUND[1])],
    }
    parts = [x for spans in out.values() for x in spans]
    if sum(b - a for a, b in parts) != size(parts) or without(
        [(SOUND[0], end), (BANKS, SOUND[1])], merge(parts)
    ):
        raise SystemExit("the sound's parts overlap or leave a hole")
    return out


def unheard(
    text: str, starts: list[tuple[int, int]], parts: Mapping[str, list[Span]]
) -> tuple[list[str], dict[str, int]]:
    """Of listen()'s record: what a song or an effect read outside itself and the
    driver's own tables, and by class how many bytes any run read."""
    last = parts["effects"][-1][1]
    ends = [at for _, at in starts[1:]] + [last]
    own = {n: (at, end) for (n, at), end in zip(starts, ends, strict=True)}
    shared = [NO_INSTRUMENT, *parts["tables"], *parts["requests"]]
    shared += parts["jump tables"]
    strange, everything, heard = [], [], set()
    for line in text.splitlines():
        n, *spans = line.split()
        read = merge(shape_of(spans))
        everything += read
        heard.add(int(n))
        mine = [own[int(n)]] if int(n) >= 0 else [*parts["songs"], *parts["effects"]]
        out = without(read, merge([*shared, *mine]))
        strange += [f"{int(n):02X} read {x}" for x in hexes(out)]
    strange += [f"{n:02X} was not asked for" for n in sorted({*own, -1} - heard)]
    return strange, {
        k: size(v) - size(without(merge(v), merge(everything)))
        for k, v in parts.items()
        if k not in ("driver", "Z80", "samples")  # not for the 68000 to read as data
    }


def outgrown(players: Mapping[str, int], core: int, songs: int) -> list[str]:
    """The packs (bytes with index) that are larger than their regions."""
    rooms = {**dict.fromkeys(players, SLOT), "core": CORE, "songs": RING}
    packs = {**players, "core": core, "songs": songs}
    return [f"{k}: {n} B for {rooms[k]}" for k, n in packs.items() if n > rooms[k]]


# Kinds' bytes that a place uses without the kind: a metasprite that others draw too;
# the start of Axel's animations, where a DMA of the asked-for 7.0 runs on (Japan's 6.0
# too); Shiva's art behind kind $3A's, as the game always sends 1,312 B there.
SHARED = {
    "us": ["245EDA+21", "114B00+96", "1A5F6E+576"],
    "jp": ["245C8E+21", "114B00+64"],
}
SHARED["eu"] = SHARED["us"]
# What is not code below $050000. A table that core() loses would be called code.
TABLES = {"us": 78_312, "jp": 79_134, "eu": 78_312}
# Bytes there that a place reads though they are code: this many at most, but for two
# asked-for places of Japan's, which read most of $000200-$001CEA.
ODD = 42
ASTRAY = {("jp", "6.0"): 4_177, ("jp", "7.0"): 4_062}
# How many streams only the code names. More would mean that a record is lost.
STRAY = {"us": 1, "jp": 2, "eu": 1}


def shape_of(spans: Iterable[str]) -> list[Span]:
    """What hexes() wrote."""
    parts = (x.split("+") for x in spans)
    return [(int(a, 16), int(a, 16) + int(n)) for a, n in parts]


def missing(
    layout: Mapping[str, Any],
    place: str,
    used: Iterable[Span],
    streams: Iterable[str],
    players: Iterable[str] = (),
) -> list[str]:
    """What was read or sent at a place, and unpacked, and is in none of the packs that
    the layout gives to the place, nor in those of the players (kinds, in hex)."""
    here = layout["places"].get(place, {})
    have = shape_of([*layout["core"], *layout["songs"], *layout["not_in_packs"]])
    for part in ("other_art", "data"):
        have += shape_of(here.get(part, []))
    tables = {k: t for key, t in layout["kinds"].items() for k in key.split()}
    for k in [*here.get("kinds", []), *players]:
        have += shape_of(tables[k]["art"] + tables[k]["animations"])
    for k in here.get("animations_of", []):
        have += shape_of(tables[k]["animations"])
    lost = hexes(without(merge(used), merge(have)))
    return lost + sorted(set(streams) - set(here.get("nem", []) + here.get("eni", [])))


def faults(
    layout: Mapping[str, Any], place: str, shared: Iterable[str] = (), odd: int = ODD
) -> list[str]:
    """What missing() cannot see, because what no pack explains becomes "other art" or
    "data": art or animations there of a kind that the place does not name (`shared` is
    known and explained), and more than `odd` bytes of the program's part."""
    here = layout["places"][place]
    tables = {k: t for key, t in layout["kinds"].items() for k in key.split()}
    listed = [x for t in tables.values() for part in t.values() for x in part]
    known = [*shared]
    if "kinds" not in here:  # a screen shows players' art without their packs
        known += [x for k in layout["players"].values() for x in tables[k]["art"]]
    rest = shape_of([*here["other_art"], *here["data"]])
    low = size(rest) - size(without(merge(rest), [(0, PROGRAM)]))
    rest = without(merge(rest), merge(shape_of(known)))
    strange = without(rest, without(rest, merge(shape_of(listed))))
    out = [f"{x} of a kind not named" for x in hexes(strange)]
    return out if low <= odd else [*out, f"{low} B of tables that the core lacks"]


def partition(
    layout: Mapping[str, Any], packed: Iterable[Span], end: int
) -> list[Span]:
    """The bytes of the cartridge that are in no pack, no stream and no list. Of the
    streams (`packed`) only those count that a pack or streams_in_no_place has."""
    parts = [*layout["core"], *layout["songs"], *layout["code"]]
    parts += [*layout["not_in_packs"]]
    parts += [*layout["blank"], *layout["in_no_pack"], *in_packs(layout)]
    listed = {x for _, x in layout["streams_in_no_place"]}
    for label, here in layout["places"].items():
        if label not in LEFT_OUT:
            listed |= {*here["nem"], *here["eni"]}
    streams = [(a, b) for a, b in packed if f"{a:06X}" in listed]
    return without([(0, end)], merge([*shape_of(parts), *streams]))


def unheld(
    seen: Seen, layout: Mapping[str, Any], known: Mapping[int, sor3_code.Reason]
) -> tuple[dict[str, list[str]], list[str]]:
    """What code names and a place that can run it lacks: by the reason in `known`, and
    the rest. What `known` explains must be in the places that it names, or somewhere
    if it names none, but for numbers and code that nothing runs.
    A stream that a kind's code names must be there in play, not at the set-up only."""
    tables = {k: t for key, t in layout["kinds"].items() for k in key.split()}
    held, there, during = {}, {}, {}
    for label, here in layout["places"].items():
        spans = [*layout["core"], *layout["songs"], *layout["not_in_packs"]]
        spans += [*here["other_art"], *here["data"]]
        for k in [*here["players"], *here.get("kinds", [])]:
            spans += [*tables[k]["art"], *tables[k]["animations"]]
        for k in here.get("animations_of", []):
            spans += tables[k]["animations"]
        held[label] = (
            merge([*shape_of(spans), (0, PROGRAM)]),
            {int(x, 16) for x in (*here["nem"], *here["eni"])},
        )
        if "kinds" in here and label not in DEMOS:
            there[label] = {int(k, 16) for k in (*here["kinds"], *here["players"])}
            during[label] = {int(x, 16) for x in here["in_play"]}
    out: dict[str, list[str]] = defaultdict(list)
    rest = []
    asked = sor3_code.named(seen.code)
    for at, where in sor3_code.queued(seen.code).items():
        asked[at] = asked.get(at, set()) | where
    for at, where in sorted(asked.items()):
        sections, modes = sor3_code.users(seen.code, there, where)
        use = sections | {f"mode {4 * (m // 4):02X}" for m in modes}
        have = {p for p, (x, y) in held.items() if at in y or inside(x, at, at + 1)}
        lack = sorted(use - have - {*LEFT_OUT})
        if at in known:
            reason, must = known[at]
            if not have.issuperset(must) or not (have or reason in sor3_code.NOWHERE):
                rest.append(f"{at:06X}: {' '.join(sorted({*must} - have))}, {reason}")
        if at in known and (lack or not have):
            many = f"{len(lack)} places" if len(lack) > 8 else " ".join(lack) or "all"
            out[reason].append(f"{at:06X}: {many}")
        elif lack or not have:
            rest.append(f"{at:06X}: {' '.join(lack)}")
        for label, kinds in there.items():
            late = at in held[label][1] - during[label] and label not in LEFT_OUT
            by_kind = any(where & seen.code.kinds.get(k, set()) for k in kinds)
            if late and by_kind and at not in known:
                rest.append(f"{at:06X}: {label}, only at the set-up")
    return dict(out), rest


def sorts(
    left: Iterable[Span],
    of: Mapping[str, Iterable[Span]],
    kinds: Iterable[Span],
    size_of_rom: int,
) -> dict[str, Any]:
    """What the bytes in no pack are: how many ranges and bytes of each sort in `of`, in
    that order; then fewer than 4 B between two things, and what lies between two spans
    of kinds' art or frames, where no kind's table leads. All others are listed."""
    out: dict[str, Any] = {}
    rest = merge(left)
    held = without([(PROGRAM, size_of_rom)], rest)
    kinds = merge(kinds)
    for name, spans in of.items():
        left_now = without(rest, merge(spans))
        gone = without(rest, left_now)
        out[name] = [len(gone), size(gone)]
        rest = left_now
    short = [x for x in rest if x[1] - x[0] < 4]
    out["under 4 B"] = [len(short), size(short)]
    ends, starts = {b for _, b in held}, {a for a, _ in held}
    between = [
        (a, b)
        for a, b in rest
        if b - a >= 4
        and ((a in ends and inside(kinds, a - 1, a)) or inside(kinds, a, b))
        and ((b in starts and inside(kinds, b, b + 1)) or inside(kinds, a, b))
    ]
    out["between kinds' art or frames"] = [len(between), size(between)]
    out["others"] = hexes(x for x in rest if x not in short and x not in between)
    return out


def packed_kinds(layout: Mapping[str, Any]) -> set[str]:
    return {
        k
        for label, x in layout["places"].items()
        if label not in LEFT_OUT
        for k in (*x["players"], *x.get("kinds", []), *x.get("animations_of", []))
    }


def left_out_alone(rom: bytes, layout: Mapping[str, Any]) -> list[Span]:
    """What 6.0 and 7.0 read, and their rows and lists (listed()), which no run reads
    whole, up to the next section's."""
    out = []
    for label in LEFT_OUT:
        here = layout["places"][label]
        out += shape_of([*here["data"], *here["other_art"]])
        stage = int(label[0])
        at = LISTS + 2 * stage
        at += word(rom, at)
        row, following = (
            int.from_bytes(rom[at + i : at + i + 4], "big") for i in (0, 4)
        )
        out.append((row, following))
        first, after = (int.from_bytes(rom[x : x + 4], "big") for x in (row, following))
        out.append((first, after))
    return out


def in_packs(layout: Mapping[str, Any]) -> list[str]:
    """What the players' and the places' packs hold uncompressed."""
    tables = {k: t for key, t in layout["kinds"].items() for k in key.split()}
    out = [
        x
        for k in layout["players"].values()
        for part in tables[k].values()
        for x in part
    ]
    for label, here in layout["places"].items():
        if label in LEFT_OUT:
            continue
        out += [*here["other_art"], *here["data"]]
        for k in here.get("kinds", []):
            out += [*tables[k]["art"], *tables[k]["animations"]]
        for k in here.get("animations_of", []):
            out += tables[k]["animations"]
    return out


def left_over(layout: Mapping[str, Any]) -> list[Span]:
    """What the layout names uncompressed and no pack has: kinds that no packed place
    names, and what only LEFT_OUT reads. partition() cannot see all of it, for some lies
    inside a stream, which is stored unpacked."""
    named = [x for t in layout["kinds"].values() for part in t.values() for x in part]
    for here in layout["places"].values():
        named += [*here["other_art"], *here["data"]]
    have = [*layout["core"], *layout["code"], *layout["not_in_packs"]]
    have += in_packs(layout)
    return without(merge(shape_of(named)), merge(shape_of(have)))


def span_list(packs: Iterable[Iterable[Span]]) -> list[Span]:
    """The list in High WRAM of the open packs' spans: sorted by start, each with
    its own end. A span that ends no later than one before it is left out. So starts and
    ends both rise, and the last start at or below an address is the span that reaches
    furthest from it."""
    out: list[Span] = []
    for a, b in sorted((x for p in packs for x in p), key=lambda x: (x[0], -x[1])):
        if not out or b > out[-1][1]:
            out.append((a, b))
    return out


def crowd(layout: Mapping[str, Any]) -> dict[str, Any]:
    """The longest list, and the most entries that a search by 4 KiB page has to halve
    (the page's and the one before), in any section or demo, any two players."""
    tables = {
        k: shape_of([*t["art"], *t["animations"]])
        for key, t in layout["kinds"].items()
        for k in key.split()
    }
    longest, most = (0, "", ""), (0, "", "")
    for label, here in layout["places"].items():
        if "kinds" not in here:
            continue
        own = [*layout["core"], *layout["songs"], *here["other_art"], *here["data"]]
        for a in here["players"]:
            for b in here["players"]:
                if a > b:
                    continue
                kinds = {*here["kinds"], a, b}
                spans = span_list([shape_of(own), *(tables[k] for k in kinds)])
                page = max(Counter(x >> 12 for x, _ in spans).values()) + 1
                longest = max(longest, (len(spans), label, f"{a} {b}"))
                most = max(most, (page, label, f"{a} {b}"))
    return {"spans": longest, "in_a_page": most, "steps": most[0].bit_length()}


def program(rate: float, code: int, tables: int) -> int:
    """High WRAM left (below 0: missing) beside SoR2's work areas."""
    return HIGH - WORK - tables - REST - DRIVER - round(rate * code)


def census(out: Path) -> dict[str, set[Stream]]:
    """The streams that M4.1a's census reads in the code of the callers."""
    probe = ROOT / "research/m4.1a-probes/census.py"
    subprocess.run([sys.executable, str(probe)], check=True, capture_output=True)
    found = {}
    for edition in EDITIONS:
        lists = json.loads((out / f"st_{edition[0]}.json").read_text())
        found[edition] = {(k, x) for k in ("nem", "eni") for x in lists[k]}
    return found


def places(numbers: Iterable[int]) -> str:
    return " ".join(PLACE[p] for p in sorted(set(numbers)))


def hexes(spans: Iterable[Span]) -> list[str]:
    return [f"{a:06X}+{b - a}" for a, b in spans]


@dataclass
class Seen:
    """What an edition's runs did, by place."""

    rom: bytes
    kinds: list[Animations]
    uses: dict[str, list[Use]]  # routes, pokes
    there: dict[int, set[int]]  # kinds of object
    live: dict[int, set[int]]  # those that were there in play
    vdp: dict[int, list[int]]
    read: array[int]
    lists: dict[int, Lists]
    code: Code


def observed(out: Path, name: str) -> Seen:
    rom = (ROOT / "local/inputs" / EDITIONS[name][1]).read_bytes()
    text = {w: (out / f"{name}.{w}.txt").read_text() for w in ("routes", "pokes")}
    there: dict[int, set[int]] = defaultdict(set)
    live: dict[int, set[int]] = defaultdict(set)
    vdp: dict[int, list[int]] = {}
    for line in (text["routes"] + text["pokes"]).splitlines():
        f = line.split()
        if f[0] == "obj":
            there[int(f[1])] |= {int(x, 16) for x in f[2:]}
        elif f[0] == "live":
            live[int(f[1])] |= {int(x, 16) for x in f[2:]}
        elif f[0] == "vdp":
            old = vdp.get(int(f[1]), [0] * 6)
            vdp[int(f[1])] = [max(a, int(b)) for a, b in zip(old, f[2:], strict=True)]
    read = plane(out / f"{name}.routes")
    more = plane(out / f"{name}.pokes")
    where = [(stage, x) for stage, n in enumerate(SECTIONS) for x in range(n)]
    code = sor3_code.read(rom)
    by_code = [sor3_code.made(code, x) for x in (sor3_code.KIND, sor3_code.NAME)]
    return Seen(
        rom,
        animations(rom, PICTURES[name]),
        {w: list(uses(t.splitlines())) for w, t in text.items()},
        *(there, live, vdp),
        array("Q", (a | b for a, b in zip(read, more, strict=True))),
        {
            p: listed(rom, AT[name], *at, *by_code)
            for p, at in enumerate(where)
            if PLACE[p] not in LEFT_OUT
        },
        code,
    )


def drawn(kind: int, kinds: Iterable[Animations], read: list[Span]) -> bool:
    """Did a run read a byte of this kind's animations that no other kind has? Only
    that shows it: $42 has metasprites of the player Shiva's."""
    mine = [x for a in kinds if kind in a.kinds for x in a.data]
    others = merge(x for a in kinds if kind not in a.kinds for x in a.data)
    alone = without(mine, others)
    return size(without(alone, read)) < size(alone)


def tables_of(seen: Seen) -> list[tuple[int, ...]]:
    """For each byte the kinds whose art or animations it is, a table by its first."""
    out: list[tuple[int, ...]] = [()] * len(seen.rom)
    for table in seen.kinds:
        for a, b in merge([*table.art, *table.data]):
            for x in range(a, b):
                out[x] += (table.kinds[0],)
    return out


def twins(runs: Mapping[str, Seen]) -> dict[tuple[str, str], array[int]]:
    """For each pair of editions: where each byte of the first from $050000 on is in the
    second, or -1 where that has no such byte. M4.1b's alignment, which can take a blank
    tile for another's: so a kind's bytes must be the same kind's in both. Japan and
    Europe go through the USA, so what Japan's runs used is alike in the other two."""
    programs = {name: Program(name, x.rom, "sor3") for name, x in runs.items()}
    of = {name: tables_of(x) for name, x in runs.items()}
    rom = {name: x.rom for name, x in runs.items()}
    out = {(a, b): array("i", [-1]) * len(rom[a]) for a, b in permutations(runs, 2)}
    first, *others = runs
    for b in others:
        for x, y in enumerate(Alignment(programs[first], programs[b]).place):
            if min(x, y) < PROGRAM or rom[first][x] != rom[b][y]:
                continue
            if of[first][x] == of[b][y]:
                out[first, b][x], out[b, first][y] = y, x
    for a, b in permutations(others, 2):
        for x, middle in enumerate(out[a, first]):
            if middle >= 0:
                out[a, b][x] = out[first, b][middle]
    return out


def lent(one: Seen, other: Seen, twin: Sequence[int]) -> Seen:
    """What the runs of `other` did at each place, at the addresses of `one` (`twin`:
    from other's to one's), as far as `one` has the same bytes. A kind that the lists of
    a section name in `other` and not in `one` is left out, with its art and animations;
    so are the places that get no packs."""
    of = {k: a for a in other.kinds for k in a.kinds}
    gone = {p: x.kinds - one.lists[p].kinds for p, x in other.lists.items()}
    barred = {
        p: merge(x for k in kinds if k in of for x in [*of[k].art, *of[k].data])
        for p, kinds in gone.items()
    }
    read = array("Q", [0]) * len(one.rom)
    kept = sum(1 << p for p in PACKED)
    away = {
        x: sum(1 << q for q, spans in barred.items() if inside(spans, x, x + 1))
        for spans in barred.values()
        for a, b in spans
        for x in range(a, b)
    }
    for x, bits in enumerate(other.read):
        if bits and twin[x] >= 0:
            read[twin[x]] = bits & kept & ~away.get(x, 0)
    many = []
    for use in (u for x in other.uses.values() for u in x if u.place in PACKED):
        spans = [(use.source, use.source + use.length)]
        if use.kind == "dma":
            spans = carried(without(spans, barred.get(use.place, [])), twin)
        elif to := unpacked(other.rom, (use.kind, use.source)):
            # A stream is there only as a whole.
            spans = carried([(use.source, use.source + to[0])], twin)
            spans = [x for x in spans if x[1] - x[0] == to[0]]
        else:
            spans = []
        for a, b in spans:
            length = b - a if use.kind == "dma" else use.length
            many.append(replace(use, source=a, length=length))

    def those(kinds: Mapping[int, set[int]]) -> dict[int, set[int]]:
        return {p: k - gone.get(p, set()) for p, k in kinds.items() if p in PACKED}

    return replace(
        one,
        uses={"lent": many},
        there=those(other.there),
        live=those(other.live),
        read=read,
    )


def edition(
    out: Path,
    name: str,
    code: set[Stream],
    runs: Mapping[str, Seen],
    twin: Mapping[tuple[str, str], Sequence[int]],
) -> tuple[Any, Any]:
    """The figures and the layout of one edition. A place gets what the runs of any
    edition used there, if this cartridge has it (lent())."""
    own_runs = runs[name]
    borrowed = [lent(own_runs, runs[e], twin[e, name]) for e in runs if e != name]
    rom, kinds, vdp = own_runs.rom, own_runs.kinds, own_runs.vdp
    of = {k: a for a in kinds for k in a.kinds}
    players = {k: of[k] for k in PLAYERS}
    seen = {**own_runs.uses, "lent": [u for x in borrowed for u in x.uses["lent"]]}
    start = PLACE.index("demo start")  # read before each demo

    streams: dict[Stream, dict[str, set[int]]] = {
        x: {"routes": set(), "pokes": set(), "lent": set(), "play": set()} for x in code
    }
    for p, named in own_runs.lists.items():
        maybe = {*MAYBE[name].get(PLACE[p], [])}
        for x in named.streams | named.later | maybe:
            at = streams.setdefault(
                x, {w: set() for w in ("routes", "pokes", "lent", "play")}
            )
            at["lent"].add(p)
            if x in named.later | maybe:
                at["play"].add(p)
    # Who played in a run at a place. After a change at "CONTINUE" the picture of the
    # character before is still sent for some frames.
    played: dict[tuple[str, int], set[int]] = defaultdict(set)
    for use in (u for many in seen.values() for u in many):
        played[use.run, use.place] |= {*use.players}
    moved: dict[int, list[Span]] = defaultdict(list)
    borrowed_art: dict[int, list[Span]] = defaultdict(list)
    for how, many in seen.items():
        for use in many:
            key = use.kind, use.source
            if use.kind in ("nem", "eni"):
                at = streams.setdefault(
                    key, {w: set() for w in ("routes", "pokes", "lent", "play")}
                )
                at[how].add(use.place)
                if use.in_play:
                    at["play"].add(use.place)
            elif use.kind == "dma":
                to = moved if how != "lent" else borrowed_art
                to[use.place].append((use.source, use.source + use.length))
    sizes = {x: n for x in streams if (n := unpacked(rom, x)) is not None}
    # A Nemesis stream's code table is an entry of its own in the pack (M4.2e-nemesis).
    tables_of = {x: len(nemesis.code_table(rom, x[1])) for x in sizes if x[0] == "nem"}

    def held(some: Sequence[Stream]) -> tuple[int, int]:
        """The bytes and entries of these streams in a pack."""
        beside = [tables_of[x] for x in some if x in tables_of]
        return sum(sizes[x][1] for x in some) + sum(beside), len(some) + len(beside)

    there: dict[int, set[int]] = defaultdict(set)
    live: dict[int, set[int]] = defaultdict(set)
    for runs_of in (own_runs, *borrowed):
        for p, k in runs_of.there.items():
            there[p] |= k
        for p, k in runs_of.live.items():
            live[p] |= k
    # `searches` counted the same frames, and the searches; `spans` comes before it.
    counted = out / f"{name}.searches.txt"
    cpu, hot = reads(counted.read_text() if counted.exists() else "")

    all_art = merge(x for a in kinds for x in a.art)
    all_data = merge(x for a in kinds for x in a.data)
    packed = [(x[1], x[1] + n[0]) for x, n in sizes.items()]
    code_spans = program_code(rom)
    program_tables = core(code_spans)
    parts = sound(rom, code_spans)
    heard = [*parts["tables"], *parts["requests"], *parts["effects"]]
    tables = merge([NO_INSTRUMENT, *program_tables, *heard])
    known = merge([*all_art, *all_data, *packed, (0, PROGRAM), SOUND])
    read = own_runs.read
    everyone = array("Q", read)
    for lender in borrowed:
        for i, value in enumerate(lender.read):
            everyone[i] |= value

    figures: dict[str, Any] = {}
    of_screens = sor3_code.of_screens(own_runs.code)
    unforeseen: list[str] = []  # a kind that lists and code do not lead to
    sections: dict[str, Section] = {}
    layout: dict[str, Any] = {
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "enigma_index0": [
            f"{x[1]:06X}" for x in sorted(sizes) if x[0] == "eni" and rom[x[1]] == 0
        ],
        "players": {PLAYERS[k]: f"{k:X}" for k in PLAYERS},
        "kinds": {
            " ".join(f"{k:X}" for k in a.kinds): {
                "art": hexes(a.art),
                "animations": hexes(a.data),
            }
            for a in kinds
        },
        "core": hexes(tables),
        "songs": hexes(parts["songs"]),
        "not_in_packs": hexes(
            merge(
                [
                    *without([(0, 0x200)], [NO_INSTRUMENT]),
                    *(*parts["jump tables"], *parts["Z80"], *parts["samples"]),
                ]
            )
        ),
        "streams_in_no_place": [
            [x[0], f"{x[1]:06X}"]
            for x in sorted(sizes, key=lambda x: x[1])
            if not streams_at(streams[x], PACKED)
        ],
        "places": {},
    }
    lost: dict[str, list[str]] = {}
    for p, label in enumerate(PLACE):
        if p == start:
            continue
        also = {p, start} if label in DEMOS else {p}
        here = [x for x in sizes if streams_at(streams[x], also)]
        during = [x for x in here if p in streams[x]["play"]]
        kinds_here = {k for q in also for k in there[q]}
        bits = spans_of(everyone, sum(1 << q for q in also))
        lists = own_runs.lists.get(p, Lists(set(), set(), set(), [], []))
        if name in RESULT and label == RESULT[name][0]:
            lists.spans.extend(battle_texts(rom, *RESULT[name][1:]))
        if name in LATE_STEP and label == LATE_STEP[name][0]:
            lists.spans.append(LATE_STEP[name][1:])
        if label in ("mode 14", "mode 24", "mode 2C"):
            # Their code can call the routine that draws names, $0041B6.
            any_section = own_runs.lists[0]
            lists.spans.append(any_section.spans[0])
            tiles = {AT[name].names + word(rom, AT[name].names + 2 * n) for n in NAMES}
            lists.names.extend((a, a + NAME) for a in tiles)
            lists.names.append((AT[name].names + NAME, AT[name].names + 2 * NAME))
        # On a demo or a screen, players of the game before still lie in work RAM.
        playing = {k for k in players if p < IN_PLAY or drawn(k, kinds, bits)}
        mine = {k: players[k] for k in players if k in playing and p < SCREEN}
        sent = merge(s for q in also for s in [*moved[q], *borrowed_art[q]])
        # Before play, objects of the place before lie in work RAM: they read nothing.
        # What an enemy shares with a player proves nothing: the player may read it.
        theirs = merge(x for a in mine.values() for x in a.data)
        alone = {k: without(of[k].data, theirs) for k in kinds_here if k in of}
        own = sorted(
            k
            for k in kinds_here
            if k in of
            and k not in mine
            and (k in live[p] or size(without(alone[k], bits)) < size(alone[k]))
            and (k in playing or k not in players)
        )
        if p < IN_PLAY and label not in LEFT_OUT:
            unforeseen += [
                f"{label} {k:X}" for k in own if k not in lists.kinds | of_screens
            ]
        own = sorted({*own, *lists.kinds} & {*of} - {*mine})
        frames = merge(x for k in own for x in of[k].data)
        art = merge(x for k in own for x in of[k].art) if p < SCREEN else []
        # Everything else that was sent or read there, in no pack so far.
        base = [*tables, (0, 0x200), SOUND]
        packs = merge(
            [
                *(*frames, *art, *base),
                *(s for a in mine.values() for s in [*a.art, *a.data]),
            ]
        )
        # A player's art is in his pack only if he plays.
        dmas = {
            (u.source, u.source + u.length, frozenset(played[u.run, u.place]))
            for many in seen.values()
            for u in many
            if u.kind == "dma" and u.place in also
        }
        with_art = {
            both: merge(
                [*art, *(x for k in both if k in mine for x in mine[k].art), *base]
            )
            for both in {both for _, _, both in dmas}
        }
        dma = merge(
            [
                *(x for a, b, both in dmas for x in without([(a, b)], with_art[both])),
                *lists.names,
            ]
        )
        # Tables and fonts are often read in part. A hole in them is filled up to 256 B,
        # but not with what belongs to a kind or to the program.
        used = without(merge([*bits, *lists.spans]), merge([*packs, *dma]))
        wide = without(near(used, 256), merge([*all_art, *all_data, (0, PROGRAM)]))
        data = without(merge([*near(used), *wide]), merge([*packs, *dma]))
        if not (here or own or dma or data):
            continue
        load, in_load = held([x for x in here if x not in during])
        play, in_play = held(during)
        part = Section(load, play, size(dma), size(data), size(frames), art)
        other = len(art) + len(frames) + len(dma)
        part.entries = in_load, in_play, len(data), other
        sections[label] = part
        row: dict[str, Any] = {
            "load": part.load,
            "play": part.play,
            "moving_art": part.moving,
            "data": part.data,
            "animations": part.frames,
            "enemy_art": size(part.art),
            "index": sum(part.packs())
            - sum((part.load, part.play, part.moving, part.data, part.frames))
            - size(part.art),
            "sum": sum(part.packs()),
            "sum_in_play": sum(part.packs()[1:]),
            "packed_streams": sum(sizes[x][0] for x in here),
        }
        if part.taken() > ROOM:
            row["two_steps"] = part.two_steps()
        if mine:
            row["worst_with_players"] = worst(part, mine)
        if p in vdp:
            row["vdp"] = vdp[p]
        if p in cpu:
            row["reads"] = cpu[p]
        if none := sorted(kinds_here - set(of)):
            row["kinds_without_pictures"] = [f"{k:X}" for k in none]
        figures[label] = row
        layout["places"][label] = {
            "nem": [f"{x[1]:06X}" for x in sorted(here) if x[0] == "nem"],
            "eni": [f"{x[1]:06X}" for x in sorted(here) if x[0] == "eni"],
            "in_play": [f"{x[1]:06X}" for x in sorted(during)],
            "players": [f"{k:X}" for k in mine],
            "kinds" if p < SCREEN else "animations_of": [f"{k:X}" for k in own],
            "other_art": hexes(dma),
            "data": hexes(data),
        }
        asked = [f"{x[1]:06X}" for x in streams if streams_at(streams[x], also)]
        with_players = layout["places"][label]["players"]
        gone = missing(layout, label, [*bits, *sent, *lists.spans], asked, with_players)
        gone += faults(layout, label, SHARED[name], ASTRAY.get((name, label), ODD))
        if p < IN_PLAY and vdp[p][5] and not dmas:
            gone.append("DMA counted, none listed")
        if gone:
            lost[label] = gone
    lacking, more = unheld(own_runs, layout, LACKING[name])
    if more:
        lost["named by code"] = more
    if unforeseen:
        lost["kinds that neither lists nor code lead to"] = unforeseen
    for label in PLACE[:SCREEN]:
        if label not in figures:
            lost[label] = ["no run gave anything for it"]
    if size(program_tables) != TABLES[name]:
        lost["core"] = [f"{size(program_tables)} B, not {TABLES[name]}"]
    stray = [f"{x[1]:06X}" for x in sizes if not streams_at(streams[x], ANY)]
    if len(stray) != STRAY[name]:
        lost["no place"] = stray
    if lost:
        raise SystemExit(f"{name}: used at a place, and not in its packs: {lost}")

    taken = [*known, *(s for m in moved.values() for s in m)]
    unread = without([(PROGRAM, len(rom))], merge(taken))
    never = without(unread, spans_of(read, ~0))
    blank = [(a, a + n) for a, n in fill_runs(rom).ranges()]
    layout["code"] = hexes(
        [*without([(0x200, PROGRAM)], program_tables), *parts["driver"]]
    )
    left = left_over(layout)
    layout["blank"], layout["in_no_pack"] = [], hexes(left)
    rest = partition(layout, packed, len(rom))
    layout["blank"] = hexes(without(rest, without(rest, blank)))
    layout["in_no_pack"] = hexes(merge([*left, *without(rest, blank)]))
    if gap := partition(layout, packed, len(rom)):
        raise SystemExit(f"{name}: in no list: {hexes(gap)}")
    write_spans(out / f"{name}.spans", layout)
    rest = shape_of(layout["in_no_pack"])
    single = [filled(size(x), len(x)) for x in (tables, parts["songs"])]
    of_players = {PLAYERS[k]: pack(a) for k, a in players.items()}
    if large := outgrown(of_players, single[0], single[1]):
        raise SystemExit(f"{name}: larger than their regions: {large}")
    if large := [k for k, x in sections.items() if x.most() > ROOM - LATE]:
        raise SystemExit(f"{name}: no room for late reads: {large}")
    single += of_players.values()
    met = {k for kinds_there in own_runs.there.values() for k in kinds_there}
    result = {
        "streams": [
            [
                *(x[0], f"{x[1]:06X}", *(sizes.get(x) or (0, 0))),
                places(streams[x]["routes"]),
                places(streams[x]["pokes"] - streams[x]["routes"]),
                # only by another edition's runs, or in this one's own lists
                places(streams[x]["lent"] - streams[x]["routes"] - streams[x]["pokes"]),
            ]
            for x in sorted(streams, key=lambda x: x[1])
        ],
        "animations": [
            [
                *(" ".join(f"{k:X}" for k in a.kinds), a.pictures),
                *(size(a.data), size(a.art)),
                "met" if set(a.kinds) & met else "met in no run",
            ]
            for a in kinds
        ],
        "all_animations": size(all_data),
        "all_dma_art": size(all_art),
        "sent_and_not_listed": hexes(
            without(
                merge(s for m in moved.values() for s in m), merge([*all_art, SOUND])
            )
        ),
        "core": {
            "bytes": size(tables),
            "with_index": filled(size(tables), len(tables)),
            "program_tables": size(program_tables),
        },
        "songs": {"bytes": size(parts["songs"]), "with_index": single[1]},
        "sound": {k: size(v) for k, v in parts.items()},
        "players": {
            PLAYERS[k]: {
                "art": size(a.art),
                "animations": size(a.data),
                "pack": pack(a),
                "art_seen": shown(a, moved),
            }
            for k, a in players.items()
        },
        "places": figures,
        "never_read": size(never),
        "never_read_not_blank": size(without(never, blank)),
        "free_with_the_next_section": [x for x in followed(sections) if x[0] < 0],
        "reads_by_stage": by_stage(read, all_data, all_art, known),
        "span_list": crowd(layout),
        "in_no_place": [
            " ".join(f"{k:X}" for k in a.kinds)
            for a in kinds
            if not {f"{k:X}" for k in a.kinds} & packed_kinds(layout)
        ],
        "in_no_pack": size(rest),
        "in_no_pack_by_sort": sorts(
            rest,
            {
                "kinds that no place has": [
                    x
                    for a in kinds
                    if not {f"{k:X}" for k in a.kinds} & packed_kinds(layout)
                    for x in [*a.art, *a.data]
                ],
                "of 6.0 and 7.0 alone": left_out_alone(rom, layout),
                "texts": [TEXTS[name]],
            },
            [*all_art, *all_data],
            len(rom),
        ),
        "named_and_not_held": lacking,
        "hot_tables": warmest(layout, hot),
        "whole_file": whole(len(rom), [n[1] for n in sizes.values()]),
        "packs_on_disc": sum(
            x.taken() for k, x in sections.items() if k not in LEFT_OUT
        )
        + sum(map(sectors, single))
        # SFX.PAK is no SPAK: its table has a sector of its own (sfx_pak.py).
        + SECTOR
        + sectors(SAMPLES[name]),
    }
    return result, layout


def streams_at(users: Mapping[str, set[int]], at: set[int]) -> bool:
    return bool(at & (users["routes"] | users["pokes"] | users["lent"]))


def reads(text: str) -> tuple[dict[int, list[int]], dict[int, list[int]]]:
    """By place: frames; then words, most, lines, most, for tables and the rest; then
    searches, most, for both; then for Streamed and for Synthesized: the sound driver's
    words, most, and lines, most, searches, most of game and driver together. By span:
    searches and lines."""
    cpu: dict[int, list[int]] = {}
    hot: dict[int, list[int]] = {}
    for line in text.splitlines():
        f = line.split()
        if f[0] == "cpu":
            v, old = [int(x) for x in f[2:]], cpu.get(int(f[1]), [0] * 25)
            cpu[int(f[1])] = [
                old[i] + v[i] if i == 0 or i % 2 else max(old[i], v[i])
                for i in range(25)
            ]
        elif f[0] == "span":
            two = hot.get(int(f[1]), [0, 0])
            hot[int(f[1])] = [two[0] + int(f[2]), two[1] + int(f[3])]
    return cpu, hot


def write_spans(path: Path, layout: Mapping[str, Any]) -> None:
    """For BUDGET_SPANS: the core's spans from 1, then everyone else's."""
    parts = [layout["core"], layout["songs"]]
    for t in layout["kinds"].values():
        parts += [t["animations"], t["art"]]
    for place in layout["places"].values():
        parts += [place["data"], place["other_art"]]
    spans = array("H", bytes(2 * 0x300000))
    for i, (a, b) in enumerate(shape_of(x for part in parts for x in part), 1):
        for at in range(a, b):
            spans[at] = spans[at] or i
    path.write_bytes(spans.tobytes())


def warmest(layout: Mapping[str, Any], hot: Mapping[int, list[int]]) -> list[list[int]]:
    """How many bytes of the core's spans, the most read for their size first, give
    half, three quarters, nine tenths and 99 in 100 of its lines, and how many spans."""
    spans = [
        (b - a, hot.get(i, [0, 0])[1])
        for i, (a, b) in enumerate(shape_of(layout["core"]), 1)
    ]
    spans.sort(key=lambda x: -x[1] / x[0])
    every, out = sum(n for _, n in spans), []
    for part in (50, 75, 90, 99) if every else ():
        length = lines = many = 0
        while 100 * lines < part * every:
            length, lines = length + spans[many][0], lines + spans[many][1]
            many += 1
        out.append([part, length, many])
    return out


def by_stage(
    read: array[int], frames: list[Span], art: list[Span], known: list[Span]
) -> dict[str, dict[str, int]]:
    """Bytes read as data in set-up and play: of each stage, and of all."""
    out, first = {}, 0
    masks = {"all": (1 << IN_PLAY) - 1}
    for stage, n in enumerate(SECTIONS):
        masks[str(stage)] = ((1 << n) - 1) << first
        first += n
    for label, mask in masks.items():
        spans = spans_of(read, mask)

        def of(part: list[Span], spans: list[Span] = spans) -> int:
            return size(spans) - size(without(spans, part))

        out[label] = {
            "program_tables": of([(0, PROGRAM)]),
            "animations": of(frames),
            "dma_art": of(art),
            "other": size(without(spans, known)),
        }
    return out


def near(spans: Iterable[Span], gap: int = 64) -> list[Span]:
    """Neighbours joined, so that a table read in part is one span."""
    return [(a, b - gap) for a, b in merge((a, b + gap) for a, b in spans)]


def shown(player: Animations, moved: Mapping[int, list[Span]]) -> int:
    """How much of a player's art any run sent to VRAM."""
    return size(s for m in moved.values() for s in m if inside(player.art, *s))


def rows(value: Any, depth: int = 0) -> str:
    """JSON with one line for each list and for each innermost object."""
    if isinstance(value, dict) and any(
        isinstance(v, dict | list) for v in value.values()
    ):
        inner = (f"{json.dumps(k)}: {rows(v, depth + 1)}" for k, v in value.items())
        return "{\n" + ",\n".join(" " * (depth + 1) + x for x in inner) + "}"
    if isinstance(value, list) and any(isinstance(v, list) for v in value):
        return (
            "[\n" + ",\n".join(" " * (depth + 1) + json.dumps(v) for v in value) + "]"
        )
    return json.dumps(value)


def unlike(layouts: Mapping[str, Any], one: str, other: str) -> dict[str, list[str]]:
    """The bytes of data and other art that only one of two editions has at a place,
    and there the streams and kinds, for editions whose addresses are the same."""
    out = {}
    for label, a in layouts[one]["places"].items():
        b = layouts[other]["places"].get(label, {})
        if label in LEFT_OUT:
            continue
        spans = [
            merge(shape_of([*x.get("data", []), *x.get("other_art", [])]))
            for x in (a, b)
        ]
        lone = hexes([*without(*spans), *without(*reversed(spans))])
        for key in ("nem", "eni", "in_play", "players", "kinds", "animations_of"):
            lone += [f"{key} {x}" for x in {*a.get(key, [])} ^ {*b.get(key, [])}]
        if lone:
            out[label] = sorted(lone)
    return out


def ready(out: Path, steps: Iterable[str]) -> None:
    for name in EDITIONS:
        for what in steps:
            if not (path := out / f"{name}.{what}.txt").is_file():
                raise SystemExit(f"{path}: missing, so a step was not run to its end")


def report(out: Path) -> None:
    ready(out, ("routes", "pokes", "searches"))
    if not (out / "sound.txt").is_file():
        raise SystemExit(f"{out / 'sound.txt'}: missing, so step sound was not run")
    files = [ROOT / "local/inputs" / name for _, name in EDITIONS.values()]
    us, *others = [path.read_bytes() for path in files]
    if any(rom[SOUND[0] : BANKS] != us[SOUND[0] : BANKS] for rom in others):
        raise SystemExit("the editions' sound differs outside the samples")
    text = (out / "sound.txt").read_text()
    parts = sound(us, program_code(us))
    # A table that NUMBERS loses would be among the jump tables.
    if size(parts["jump tables"]) != JUMP_TABLES:
        raise SystemExit("the sound driver's jump tables have not their known size")
    strange, heard = unheard(text, entries(us), parts)
    if strange:
        raise SystemExit(f"the sound driver's reads: {strange}")
    code = census(out)
    figures: dict[str, Any] = {"sound_read": heard, "editions": {}}
    layout: dict[str, Any] = {
        "note": NOTE,
        "left_out": [*LEFT_OUT],
        "editions": {},
    }
    runs = {name: observed(out, name) for name in EDITIONS}
    twin = twins(runs)
    for name in EDITIONS:
        figures["editions"][name], layout["editions"][name] = edition(
            out, name, code[name], runs, twin
        )
    figures["unlike_in_us_and_eu"] = unlike(layout["editions"], "us", "eu")
    # The sound's data, like the animations, is in Low WRAM whatever the tables do.
    tables = max(e["core"]["program_tables"] for e in figures["editions"].values())
    # A list in High WRAM of the open packs' spans (address, size, where it lies).
    listed = 12 * max(e["span_list"]["spans"][0] for e in figures["editions"].values())
    figures["span_list"] = listed
    # With the tables in High WRAM the animations must still be found in Low WRAM: the
    # same list there too, and the core's own index can be dropped.
    tables += listed
    figures["high_wram_left"] = [
        {
            "code": which,
            "tables in High WRAM": program(RATE, n, tables),
            "and without the screens": program(RATE, n - SCREEN_CODE, tables),
            "tables in Low WRAM": program(RATE, n, 0),
            "and the list of spans in High WRAM": program(RATE, n, listed),
            "which fits up to": program(0, n, listed) * 100 // n / 100,
        }
        for which, n in CODE.items()
    ]
    packs = sum(
        e["packs_on_disc"] + e["whole_file"] for e in figures["editions"].values()
    )
    figures["disc_mib"] = round((SHELF + packs + 3 * HIGH) / 2**20 + SONGS, 1)
    layout["low_wram"] = {k: f"{v:08X}" for k, v in REGIONS.items()}
    (ROOT / "research/m4.1e-sor3-budget.json").write_text(rows(figures) + "\n")
    (ROOT / "tools/pack/sor3_layout.json").write_text(rows(layout) + "\n")


def main() -> None:
    steps = sys.argv[1:] or STEPS
    if unknown := [x for x in steps if x not in STEPS]:
        raise SystemExit(
            f"{' '.join(unknown)}: not a step; they are {', '.join(STEPS)}"
        )
    out = Path(os.environ["OUT"])
    out.mkdir(parents=True, exist_ok=True)
    cartridges(ROOT / "local/inputs")
    for name in EDITIONS:
        list(routes(name))  # each is there
    for what in steps:
        if what == "report":
            report(out)
            continue
        if what == "spans":
            ready(out, ("routes", "pokes"))
            code = census(out)
            runs = {name: observed(out, name) for name in EDITIONS}
            twin = twins(runs)
            for name in EDITIONS:
                edition(out, name, code[name], runs, twin)
            continue
        build(out)
        if what == "sound":
            listen(out)
            continue
        parts = ("routes", "pokes") if what == "record" else ("searches",)
        stop = Event()
        with ThreadPoolExecutor(3) as pool:
            jobs = [
                pool.submit(record, out, e, w, stop) for w in parts for e in EDITIONS
            ]
        for done in jobs:
            done.result()


if __name__ == "__main__":
    main()
