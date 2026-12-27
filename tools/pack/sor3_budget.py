"""M4.1e: what *SoR3* loads from the cartridge, by place in the game, and if it fits.

    OUT=/new/folder ./invenv.sh python -m tools.pack.sor3_budget [record|report]

`record` builds sor3_budget.c and runs the 22 games of M4.1c and, apart from them, every
section, scene and screen asked for by writing work RAM ("asked for"). `report` reads
what they left in OUT and the three cartridges, and writes sor3_layout.json and
research/m4.1e-sor3-budget.json. Without a word it does both. Constants that other
records measured are named with their record.
"""

from __future__ import annotations

import json
import os
import random
import re
import subprocess
import sys
from array import array
from collections import defaultdict
from collections.abc import Iterable, Iterator, Mapping
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from tools.pack import enigma, nemesis, spak
from tools.pack.sor2_census import fill_runs

ROOT = Path(__file__).resolve().parents[2]
ROUTES = ROOT / "research/m4.1c-routes"
EDITIONS = {
    "us": ("ntsc-u", "streets-of-rage-3-usa.md"),
    "jp": ("ntsc-j", "bare-knuckle-3-japan.md"),
    "eu": ("pal", "streets-of-rage-3-europe.md"),
}
SECTIONS = (3, 3, 3, 3, 8, 8, 5, 4)
MENU = "250:- 6:S 114:- 6:S 114:- 6:S 114:- 6:S 114:- 60:-"  # 790 frames
POKE = 791
SCREENS = [*range(0x02, 0x0C, 2), *range(0x10, 0x20, 2), *range(0x24, 0x30, 2)]
SCREENS += [*range(0x34, 0x48, 2)]


def build(out: Path) -> None:
    core = ROOT / "tools/host_ref/mdrt"
    parts = [
        str(core / f"{n}.c")
        for n in ["m68k", "md_bus", "md_vdp", "md_render", "md_dac"]
    ]
    flags = "-std=c11 -Wall -Wextra -Werror -O2 -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN"
    source = str(ROOT / "tools/pack/sor3_budget.c")
    command = ["clang", *flags.split(), f"-I{core}", source, *parts]
    subprocess.run([*command, "-o", str(out / "budget")], check=True)


def presses(frames: int, buttons: str, seed: int) -> str:
    """From power-on past the menu, then buttons by chance."""
    chance, kinds = random.Random(seed), buttons.split()
    spans = (
        f"8:{chance.choice(kinds)}/{chance.choice(kinds)}" for _ in range(frames // 8)
    )
    return f"{MENU} {' '.join(spans)}"


def pokes(edition: str) -> Iterator[tuple[str, list[str], str]]:
    """Places asked for by writing work RAM, not reached by play: name, options, words.
    Every section with three pairs of players, every scene and screen (as M4.1b did)."""

    def poke(*words: tuple[int, int]) -> str:
        return " ".join(f"{POKE} {a:X} {v:X}" for a, v in words)

    fight = presses(3000, "R R RB B A U D RC", 4).split()
    for one, two in ((6, 8), (0xA, 4), (0xC, 2)):
        for stage, n in enumerate(SECTIONS):
            for section in range(n):
                at = poke(
                    *((0xFB04, stage), (0xFB02, section), (0xFB00, 0x0C)),
                    *((0xFF18, one), (0xFF1A, two), (0xDF0C, one), (0xE00C, two)),
                    *((0xDF00, 0x58), (0xE000, 0x58), (0xFB06, 0)),
                )
                yield f"play-{stage}.{section}-{one:X}", ["--hold-life", *fight], at
    slow = presses(6000, "- " * 19 + "S", 5).split()
    for flags in (0, 1):  # $FF88F1 and $FF88F2: which ending
        for scene in range(14 if edition == "jp" else 15):  # Japan has no scene $E
            words = (0x88EC, scene), (0x88F0, flags), (0x88F2, flags << 8)
            yield f"scene-{scene}-{flags}", slow, poke(*words, (0xFB00, 0x24))
    menus = presses(6000, "- - - U D L R C A B S", 6).split()
    for mode in SCREENS:
        for label, script in (("slow", slow), ("menus", menus)):
            yield f"mode-{mode:02X}-{label}", script, poke((0xFB00, mode))


def routes(edition: str) -> Iterator[tuple[str, list[str], str]]:
    for path in sorted(ROUTES.glob(f"{edition}-*.txt")):
        found = re.search(r"^# options: (.*)$", path.read_text(), re.M)
        assert found, path
        options = found[1].split()[:-1]  # the last is the console
        yield path.stem, ["--script", str(path), *options], ""


def record(out: Path, edition: str, what: str) -> None:
    """Run every route or poke of an edition, one after the other, into one record."""
    region, rom = EDITIONS[edition]
    record = out / f"{edition}.{what}"
    folder = out / f"{edition}.{what}.dir"
    subprocess.run(
        ["rm", "-f", str(record), f"{record}.txt", f"{record}.log"], check=True
    )
    env = {k: v for k, v in os.environ.items() if not k.startswith("BUDGET_")}
    env |= {"BUDGET_OUT": str(record)} | (
        {"BUDGET_JAPAN": "1"} if edition == "jp" else {}
    )
    jobs = routes(edition) if what == "routes" else pokes(edition)
    for name, arguments, words in jobs:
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
        line = [x for x in done.stdout.splitlines() if x.startswith("mdrt")]
        with Path(f"{record}.log").open("a") as log:
            log.write(f"{name} {line[-1] if line else done.stderr}\n")


# ------------------------------------------------------------------ reading the record

Span = tuple[int, int]  # start, end
Stream = tuple[str, int]  # "nem" or "eni", address
SECTOR = 2048
PLACE = [f"{s}.{x}" for s, n in enumerate(SECTIONS) for x in range(n)]
PLACE += ["battle", "demos", *(f"mode {4 * i:02X}" for i in range(25))]
IN_PLAY = 37  # the sections come first
DEMOS = PLACE.index("demos")
BOOT = PLACE.index("mode 00")  # reads the whole cartridge for its checksum
PLAYERS = {0: "Ash", 2: "Shiva", 4: "Zan", 6: "Axel", 8: "Blaze", 0xA: "Skate"}
PLAYERS[0xC] = "Roo"
PICTURES = {"us": 0x1D4A, "eu": 0x1D4A, "jp": 0x2D1C}  # animation bases by kind * 2
PROGRAM = 0x50000  # code and its tables lie below
SOUND = 0x1A8000, 0x200000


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
    A frame has 8 bytes, or 14 with the VDP's source registers (the code: $001A98)."""
    n = word(rom, at)
    if not 0 < n < 200 or at & 1:
        return None
    for step in (14, 8):
        frames: list[tuple[int, int | None]] = []
        for x in range(at + 2, at + 2 + n * step, step):
            sprite = int.from_bytes(rom[x + 2 : x + 6], "big") & ~1
            if not 0x100000 <= sprite < len(rom) or word(rom, sprite) >= 80:
                break
            art = None
            if step == 14:
                if rom[x + 8 : x + 14 : 2] != b"\x95\x96\x97":
                    break
                art = (rom[x + 13] & 0x7F) << 17 | rom[x + 11] << 9 | rom[x + 9] << 1
            frames.append((sprite, art))
        else:
            return 2 + n * step, frames
    return None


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
        at, data, art, n = base, [], [], 0
        while at < end:
            to = at + (word(rom, at) ^ 0x8000) - 0x8000  # some lie before the table
            if to > at:
                end = min(end, to)
            found = picture(rom, to) if 0x100000 <= to < len(rom) else None
            at += 2
            if found is None:
                continue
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


def planes(path: Path, rom_bytes: int = 0x300000) -> tuple[array[int], bytes]:
    """Where each byte was read as data (a bit for each place), and if in play."""
    words = array("Q")
    with path.open("rb") as f:
        f.seek(rom_bytes * 8)
        words.frombytes(f.read(rom_bytes * 8))
        f.seek(rom_bytes * 36)
        return words, f.read()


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

# Low WRAM, up to the stream's ring: two slots for players, the program's tables, the
# section. A slot takes the largest player, a section what is left.
SLOT = 107 * SECTOR
CORE = 40 * SECTOR
REGIONS = {"player 1": 0x00200000, "player 2": 0x00200000 + SLOT}
REGIONS["core"] = REGIONS["player 2"] + SLOT
REGIONS["section"] = REGIONS["core"] + CORE
REGIONS["end"] = 0x002CF000
ROOM = REGIONS["end"] - REGIONS["section"]
HIGH = 0x060F8000 - 0x06004000  # High WRAM up to the limit of __end
WORK = 325_488  # SoR2's use of it without its image and core pack (M4.1b, 6)
REST = 77_914  # of an image that is not the game (M2.2c)
TABLES = 67_048  # the program's tables below $050000 (M4.1b, 6)
RATES = (7.0, 7.45, 8.36, 8.73, 8.91, 9.04)  # B of C per 68000 instruction (M4.1b, 6)
CODE = {"one": 60_227, "all": 63_647}  # instructions: the USA's; every edition's
SCREEN_CODE = 6_038  # of them only screens need
BANK = 352 * 1024  # Sound RAM for effects in Streamed
NOISE = 57_337
SAMPLES = {"us": 320_978, "jp": 344_304, "eu": 320_978}  # all 44, 8 bits (M4.1d, 4)
SONGS = 130.0  # MiB of SoR3's streams (M4.1d, 6)
SHELF = (
    95_521 * SECTOR
)  # the disc of M3.3 (hardware-m33d-sor1), with SoR1 and SoR2 on it
FILL = 50  # SH-2 cycles more for a cache line from Low WRAM: 63 for 13 (M2.2c, 3 D)
FRAME = 26_874_000 // 60  # SH-2 cycles in a frame


@dataclass
class Section:
    """What a place needs in memory beside the players and the core, in bytes."""

    load: int  # streams unpacked while it is set up, unpacked size
    play: int  # streams unpacked during play
    moving: int  # other art sent by DMA (weapons, water, signs)
    data: int  # plain data read there: object lists, palettes, block maps
    frames: int  # animation data of its kinds, players left out
    art: list[Span]  # DMA art of its kinds, players left out
    index: int = 0  # the pack's header and one entry for each of these

    def bytes_in_play(self) -> int:
        """What must stay once the set-up's streams are in VRAM and work RAM."""
        return self.bytes() - self.load

    def bytes(self, players: Iterable[Animations] = ()) -> int:
        """Less the enemy's art that a player's pack already holds."""
        have = merge(x for p in players for x in p.art)
        plain = self.load + self.play + self.moving + self.data + self.frames
        plain += self.index
        return plain + size(without(merge(self.art), have))


def index(entries: int) -> int:
    """The header and entries of a SPAK, and 3 bytes for each entry's alignment."""
    return spak.HEADER + (spak.ENTRY + 3) * entries


def pack(player: Animations) -> int:
    entries = len(merge(player.art)) + len(merge(player.data))
    return size(player.art) + size(player.data) + index(entries)


def worst(section: Section, players: Mapping[int, Animations]) -> tuple[int, int, int]:
    """The most a section takes with one or two players of any kind, in whole sectors,
    and which: a second player of the same kind uses the first one's pack."""
    return max(
        (
            sum(sectors(pack(players[k])) for k in {a, b})
            + sectors(section.bytes(players[k] for k in {a, b})),
            *(a, b),
        )
        for a in players
        for b in players
        if a <= b
    )


def followed(sections: Mapping[str, Section]) -> list[tuple[int, str, str]]:
    """What a section leaves free, in play, with another of its stage read ahead."""
    return sorted(
        (ROOM - sectors(a.bytes_in_play()) - sectors(b.bytes()), one, two)
        for one, a in sections.items()
        for two, b in sections.items()
        if one != two and one[0] == two[0] and "." in one and "." in two
    )


def program(rate: float, code: int, core: int) -> int:
    """High WRAM left (below 0: missing) beside SoR2's work areas."""
    return HIGH - WORK - core - REST - round(rate * code)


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
    return [f"{a:06X}+{b - a:X}" for a, b in spans]


def edition(out: Path, name: str, code: set[Stream]) -> tuple[Any, Any]:
    """The figures and the layout of one edition."""
    rom = (ROOT / "local/inputs" / EDITIONS[name][1]).read_bytes()
    kinds = animations(rom, PICTURES[name])
    of = {k: a for a in kinds for k in a.kinds}
    players = {k: of[k] for k in PLAYERS}
    text = {w: (out / f"{name}.{w}.txt").read_text() for w in ("routes", "pokes")}
    seen = {w: list(uses(t.splitlines())) for w, t in text.items()}

    streams: dict[Stream, dict[str, set[int]]] = {
        x: {"routes": set(), "pokes": set(), "play": set()} for x in code
    }
    moved: dict[int, list[Span]] = defaultdict(list)
    for how, many in seen.items():
        for use in many:
            key = use.kind, use.source
            if use.kind in ("nem", "eni"):
                at = streams.setdefault(
                    key, {"routes": set(), "pokes": set(), "play": set()}
                )
                at[how].add(use.place)
                if use.in_play:
                    at["play"].add(use.place)
            elif use.kind == "dma":
                moved[use.place].append((use.source, use.source + use.length))
    sizes = {x: n for x in streams if (n := unpacked(rom, x)) is not None}

    there: dict[int, set[int]] = defaultdict(set)
    vdp: dict[int, list[int]] = {}
    cpu: dict[int, list[int]] = {}
    for line in (text["routes"] + text["pokes"]).splitlines():
        f = line.split()
        if f[0] == "obj":
            there[int(f[1])] |= {int(x, 16) for x in f[2:]}
        elif f[0] == "vdp":
            old = vdp.get(int(f[1]), [0] * 6)
            vdp[int(f[1])] = [max(a, int(b)) for a, b in zip(old, f[2:], strict=True)]
    for line in text["routes"].splitlines():
        f = line.split()
        if f[0] == "cpu":  # frames, then words, most, lines, most, for both classes
            v, old = [int(x) for x in f[2:]], cpu.get(int(f[1]), [0] * 9)
            add = (0, 1, 3, 5, 7)
            cpu[int(f[1])] = [
                old[i] + v[i] if i in add else max(old[i], v[i]) for i in range(9)
            ]

    all_art = merge(x for a in kinds for x in a.art)
    all_data = merge(x for a in kinds for x in a.data)
    packed = [(x[1], x[1] + n[0]) for x, n in sizes.items()]
    known = merge([*all_art, *all_data, *packed, (0, PROGRAM), SOUND])
    read, _ = planes(out / f"{name}.routes")
    more, _ = planes(out / f"{name}.pokes")
    read = array("Q", (a | b for a, b in zip(read, more, strict=True)))

    figures: dict[str, Any] = {}
    layout: dict[str, Any] = {}
    sections: dict[str, Section] = {}
    for p, label in enumerate(PLACE):
        here = [x for x in sizes if p in streams[x]["routes"] | streams[x]["pokes"]]
        during = [x for x in here if p in streams[x]["play"]]
        own = sorted(k for k in there[p] if k in of and k not in PLAYERS)
        # In play and in the demos the players' packs are there; a screen has none.
        packs = all_art if p <= DEMOS else []
        other = [s for s in merge(moved[p]) if not inside(packs, *s)]
        dma = without(other, merge([*packs, SOUND]))
        data = (
            [] if p == BOOT else without(spans_of(read, 1 << p), merge([*known, *dma]))
        )
        data = near(data)  # with the gaps, or a table read in part is many spans
        if not (here or own or dma or data):
            continue
        part = Section(
            sum(sizes[x][1] for x in here if x not in during),
            sum(sizes[x][1] for x in during),
            *(size(dma), size(data)),
            size(x for k in own for x in of[k].data),
            merge(x for k in own for x in of[k].art),
        )
        spans = [part.art, merge(x for k in own for x in of[k].data), dma, data]
        part.index = index(len(here) + sum(len(x) for x in spans))
        sections[label] = part
        row: dict[str, Any] = {
            "load": part.load,
            "play": part.play,
            "moving_art": part.moving,
            "data": part.data,
            "animations": part.frames,
            "enemy_art": size(part.art),
            "index": part.index,
            "sum": part.bytes(),
            "sum_in_play": part.bytes_in_play(),
            "packed_streams": sum(sizes[x][0] for x in here),
        }
        if p <= IN_PLAY:
            row["worst_with_players"] = worst(part, players)
        if p in vdp:
            row["vdp"] = vdp[p]
        if p in cpu:
            row["reads"] = cpu[p]
        figures[label] = row
        layout[label] = {
            "nem": [f"{x[1]:06X}" for x in sorted(here) if x[0] == "nem"],
            "eni": [f"{x[1]:06X}" for x in sorted(here) if x[0] == "eni"],
            "in_play": [f"{x[1]:06X}" for x in sorted(during)],
            "kinds": [f"{k:X}" for k in own],
            "moving_art": hexes(dma),
            "data": hexes(data),
        }

    unread = without(
        [(PROGRAM, len(rom))], merge([*known, *(s for m in moved.values() for s in m)])
    )
    never = without(unread, spans_of(read, ~(1 << BOOT)))
    result = {
        "streams": [
            [
                *(x[0], f"{x[1]:06X}", *(sizes.get(x) or (0, 0))),
                places(streams[x]["routes"]),
                places(streams[x]["pokes"] - streams[x]["routes"]),
            ]
            for x in sorted(streams, key=lambda x: x[1])
        ],
        "animations": [
            [" ".join(f"{k:X}" for k in a.kinds), a.pictures, size(a.data), size(a.art)]
            for a in kinds
        ],
        "all_animations": size(all_data),
        "all_dma_art": size(all_art),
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
        "never_read_not_blank": size(
            without(never, [(a, a + n) for a, n in fill_runs(rom).ranges()])
        ),
        "free_with_the_next_section": followed(sections)[:12],
        "reads_by_stage": by_stage(read, all_data, all_art, known),
        "packs_on_disc": sum(sectors(x.bytes()) for x in sections.values())
        + sum(sectors(pack(x)) for x in players.values())
        + CORE
        + sectors(SAMPLES[name]),
    }
    shape = {
        "players": {
            PLAYERS[k]: {"art": hexes(a.art), "animations": hexes(a.data)}
            for k, a in players.items()
        },
        "kinds": {
            " ".join(f"{k:X}" for k in a.kinds): {
                "art": hexes(a.art),
                "animations": hexes(a.data),
            }
            for a in kinds
            if not set(a.kinds) & set(PLAYERS)
        },
        "places": layout,
    }
    return result, shape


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


def report(out: Path) -> None:
    code = census(out)
    figures: dict[str, Any] = {"editions": {}}
    layout: dict[str, Any] = {"editions": {}}
    for name in EDITIONS:
        figures["editions"][name], layout["editions"][name] = edition(
            out, name, code[name]
        )
    figures["high_wram_left"] = [
        {
            "rate": rate,
            "code": which,
            "tables in High WRAM": program(rate, n, TABLES),
            "and without the screens": program(rate, n - SCREEN_CODE, TABLES),
            "tables in Low WRAM": program(rate, n, 0),
        }
        for rate in RATES
        for which, n in CODE.items()
    ]
    packs = sum(e["packs_on_disc"] for e in figures["editions"].values())
    figures["disc_mib"] = round((SHELF + packs + 3 * HIGH) / 2**20 + SONGS, 1)
    layout["low_wram"] = {k: f"{v:08X}" for k, v in REGIONS.items()}
    (ROOT / "research/m4.1e-sor3-budget.json").write_text(rows(figures) + "\n")
    (ROOT / "tools/pack/sor3_layout.json").write_text(rows(layout) + "\n")


def main() -> None:
    out = Path(os.environ["OUT"])
    what = sys.argv[1:] or ["record", "report"]
    if "record" in what:
        build(out)
        jobs = [(out, e, w) for w in ("routes", "pokes") for e in EDITIONS]
        with ThreadPoolExecutor(3) as pool:
            for done in [pool.submit(record, *job) for job in jobs]:
                done.result()
    if "report" in what:
        report(out)


if __name__ == "__main__":
    main()
