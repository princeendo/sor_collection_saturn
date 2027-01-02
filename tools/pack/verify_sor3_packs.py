"""Read *SoR3*'s packs back and check them (M4.1e-packs, Host tier).

    ./invenv.sh python -m tools.pack.verify_sor3_packs PACK_OUT [--inputs DIR]

PACK_OUT is pack_sor3.py's. For each cartridge in DIR:

- every uncompressed entry equals the cartridge, and every stream what the
  cartridge's own 68000 routine unpacks (``sor1_unpack_ref.c``), not our decoders;
- every Nemesis stream's code table is beside it, as the cartridge has it, to its $FF;
- each pack has the spans and streams of ``sor3_layout.json``, no more and no less,
  and its bytes add up to the budget's (``research/m4.1e-sor3-budget.json``);
- each pack is no larger than the budget's and fits its region, also beside the packs
  that are there with it, and beside the next section read ahead;
- every byte of the cartridge is in a pack, or in the layout's lists: code, blank bytes
  and bytes that no pack needs, each there for a reason that the cartridge itself shows
  (``unexplained``), and what only late reads would find, as large as in the budget;
- the file for late reads has the cartridge, and every stream of the budget's list that
  unpacks, as the cartridge's own routine unpacks it, and nothing else;
- each song, by the sound driver's own table of requests, is in the songs' pack, and
  each effect with that table and the driver's other tables in the core;
- all 44 samples are there, at the level of the other two games' effects, and each is
  what the cartridge's own sound program writes to the DAC (``sor3_sound_log.c``), at a
  rate within 1% of its mean.

A set without an edition whose cartridge is there fails, and so does a file too many.
"""

from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
import tempfile
from collections.abc import Callable, Mapping, Sequence
from pathlib import Path
from typing import Any

from tools.pack import pack_sor1, sfx_pak, spak
from tools.pack.pack_sor3 import (
    CORE,
    EDITIONS,
    FIRST,
    LAYOUT,
    PLAIN,
    PLAY,
    PLAYER,
    REPO,
    SET_UP,
    SONGS,
    Z80_HZ,
    cartridges,
    contents,
    place_id,
    samples,
    too_large,
)
from tools.pack.sor3_budget import (
    SECTOR,
    Span,
    hexes,
    inside,
    merge,
    program_code,
    sectors,
    shape_of,
    size,
    without,
)

BUDGET = REPO / "research" / "m4.1e-sor3-budget.json"
# The numbers of songs, effects and samples (M4.1d) and the samples' level: not taken
# from the packer.
COUNTS, LEVEL = (36, 92, 44), 5
# The sound's part of the cartridge, by hand from the driver's code and not from the
# tool that made the layout. 1A8A68 loads the Z80's program from Z80_PROGRAM, which ends
# where the table of requests starts (1A84F8); songs have numbers below FIRST_EFFECT.
NAME = 0x1A800C, 0x1A80A0  # between the three jumps at the start and the first routine
DEAD = 0x1A9364, bytes.fromhex("2D4800224E75")  # move.l a0,$22(a6); rts, after a bra
DRIVER, Z80_PROGRAM, REQUESTS = 0x1A8000, 0x1A9FAE, 0x1AA6E4
BANKS, BANKS_END = 0x1D0000, 0x200000  # six of 32 KiB
FIRST_EFFECT = 0x40
# What songs and effects read besides themselves: the "instrument" at address 0, the
# carriers of an algorithm, the volumes, pitches and envelopes, the table of requests.
SHARED = [(4, 8), (0x1A9084, 0x1A908C), (0x1A9EFA, Z80_PROGRAM), (REQUESTS, 0x1AAAE4)]
# Nemesis to RAM and Enigma (M4.1a).
ROUTINES = {
    "us": ("1464", "1592"),
    "jp": ("2436", "2564"),
    "eu": ("1464", "1592"),
}
Unpacked = dict[tuple[str, int], tuple[bytes, int]]
Unpack = Callable[[str, bytes, Sequence[tuple[str, int]]], Unpacked]
Played = dict[int, tuple[bytes, float]]  # by number: the DAC's bytes and their rate
Play = Callable[[bytes, Sequence[int]], Played]
Code = Callable[[bytes], list[Span]]


def unpack(name: str, rom: bytes, streams: Sequence[tuple[str, int]]) -> Unpacked:
    """What the cartridge's own code makes of the streams."""
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "rom"
        path.write_bytes(rom)
        rows = [(kind, f"{a:X}") for kind, a in streams]
        out = pack_sor1.reference(path, rows, ROUTINES[name])
    return dict(zip(streams, out, strict=True))


def play(rom: bytes, numbers: Sequence[int]) -> Played:
    """What the cartridge's own sound program writes to the DAC for each sample."""
    mdrt = REPO / "tools" / "host_ref" / "mdrt"
    apart = 400  # frames: the longest sample takes 0xFFFF / 10,300 Hz * 60 = 382
    asked = [f"{60 + apart * i}:{0x200 + n:x}" for i, n in enumerate(numbers)]
    with tempfile.TemporaryDirectory() as tmp:
        tool, path, log = (Path(tmp) / x for x in ("tool", "rom", "log"))
        path.write_bytes(rom)
        sources = [REPO / "tools/audio/sor3_sound_log.c", mdrt / "m68k.c"]
        command = ["clang", "-std=c11", "-O2", f"-I{mdrt}", *map(str, sources)]
        subprocess.run([*command, "-o", str(tool)], check=True)
        frames = str(60 + apart * len(numbers))
        subprocess.run(
            [str(tool), str(path), frames, str(log), *asked],
            check=True,
            capture_output=True,
        )
        writes: dict[int, list[tuple[int, int]]] = {}
        for line in log.read_text().splitlines():
            at, port, value = line.split()
            if port == "6":
                now = writes.setdefault(int(value, 16), [])
            elif port == "5":
                now.append((int(at), int(value, 16)))
    return {
        n: (
            bytes(v for _, v in w),
            Z80_HZ * 15 * (len(w) - 1) / (w[-1][0] - w[0][0]),
        )
        for n, w in writes.items()
    }


def check_sfx(blob: bytes, rom: bytes, played: Played, count: int) -> list[str]:
    try:
        head, entries = sfx_pak.parse(blob)
    except ValueError as exc:
        return [str(exc)]
    data = blob[head["data_offset"] :][: head["data_bytes"]]
    numbers = [*samples(rom)]
    if not (len(entries) == len(numbers) == len(played) == count):
        return [f"{len(entries)} of {count} samples, {len(played)} played"]
    out = []
    for n, e in zip(numbers, entries, strict=True):
        want, rate = played.get(n, (b"", 1.0))
        got = bytes(v ^ 0x80 for v in data[e["offset"] :][: e["samples"]])
        octave = (e["pitch"] >> 11 ^ 8) - 8
        pitch = sfx_pak.SCSP_RATE * 2.0**octave * (1 + (e["pitch"] & 0x3FF) / 1024)
        if got != want or e["flags"] or abs(pitch / rate - 1) > 0.01:
            out.append(f"sample {n:02X} is not what the cartridge plays")
        if e["level"] != LEVEL:
            out.append(f"sample {n:02X}: level {e['level']}, not {LEVEL}")
    return out


def is_jump_table(rom: bytes, a: int, b: int, code: list[Span]) -> bool:
    """The driver has ``jsr a(pc,Dn)`` for it, and each word leads from it to code."""
    calls = (
        at + 2 + int.from_bytes(rom[at + 3 : at + 4], "big", signed=True)
        for at in range(max(DRIVER, a - 130), a + 126, 2)
        if rom[at : at + 2] == b"\x4e\xbb" and inside(code, at, at + 4)
    )
    steps = (int.from_bytes(rom[x : x + 2], "big", signed=True) for x in range(a, b, 2))
    return (
        DRIVER <= a < b <= Z80_PROGRAM
        and (b - a) % 2 == 0
        and a in calls
        and all(inside(code, a + x, a + x + 2) for x in steps)
    )


def unexplained(rom: bytes, here: Mapping[str, Any], code: list[Span]) -> list[str]:
    """What the layout keeps out of the packs without a reason that the cartridge shows.

    ``code`` is what the 68000 can reach. A blank span has one value. The others are the
    vectors and the header, the driver's name, 6 B of dead code, its jump tables, the
    Z80's program, and the samples' banks, if all but the samples and their tables is
    blank there."""
    out = [f"{x} is not code" for x in hexes(without(shape_of(here["code"]), code))]
    for a, b in shape_of(here["blank"]):
        if len({*rom[a:b]}) != 1 or rom[a] not in (0, 0xFF):
            out.append(f"{a:06X}+{b - a} is not blank")
    used = []
    for n, data in samples(rom).items():
        bank = BANKS + (n >> 4) * 0x8000
        entry = bank + 4 * (n & 15)
        at = bank - 0x8000 + int.from_bytes(rom[entry : entry + 2], "little")
        used += [(entry, entry + 4), (at, at + len(data))]
    banks = without([(BANKS, BANKS_END)], merge(used))
    text = all(c == 0 or 0x20 <= c < 0x7F for c in rom[slice(*NAME)])
    dead = DEAD[0], DEAD[0] + len(DEAD[1])
    whole = {
        (0, 4): True,
        (8, 0x200): True,
        NAME: text,
        dead: rom[slice(*dead)] == DEAD[1],
        (Z80_PROGRAM, REQUESTS): True,
        (BANKS, BANKS_END): all(len({*rom[a:b]}) == 1 for a, b in banks),
    }
    for a, b in shape_of(here["not_in_packs"]):
        if not whole.get((a, b)) and not is_jump_table(rom, a, b, code):
            out.append(f"{a:06X}+{b - a} is in no pack, and for no reason")
    return out


def check_sound(
    packs: Mapping[int, spak.Pack], rom: bytes, songs: int, effects: int
) -> list[str]:
    """The songs and effects by the driver's table; one ends where the next starts."""

    def held(pak: int, a: int, b: int) -> bool:
        return pak in packs and any(
            at <= a
            and b <= at + n
            and packs[pak].data[to + a - at : to + b - at] == rom[a:b]
            for at, _, to, n in packs[pak].index
        )

    table = [
        int.from_bytes(rom[at : at + 4], "big")
        for at in range(REQUESTS, REQUESTS + 1024, 4)
    ]
    starts = {n: REQUESTS + at for n, at in enumerate(table) if at}
    of_songs = [n for n in starts if n < FIRST_EFFECT]
    out = []
    if (got := (len(of_songs), len(starts) - len(of_songs))) != (songs, effects):
        out.append(f"{got[0]} songs and {got[1]} effects, not {songs} and {effects}")
    last = REQUESTS + len(rom[REQUESTS:BANKS].rstrip(b"\xff"))
    ends = [*sorted(starts.values()), last]
    for n, a in starts.items():
        pak = SONGS if n in of_songs else CORE
        if not held(pak, a, min((x for x in ends if x > a), default=a)):
            out.append(f"request {0x100 + n:03X} at {a:06X} is not in pack {pak:04X}")
    out += [
        f"{a:06X}+{b - a}, which the sound driver reads, is not in the core"
        for a, b in SHARED
        if not held(CORE, a, b)
    ]
    return out


def check_pack(
    pak: spak.Pack, rom: bytes, streams: Unpacked, spans: list[tuple[int, int]]
) -> list[str]:
    """One pack's entries against the cartridge."""
    out, raw, found = [], [], set()
    if any((pak.data_offset + at) % 4 for _, _, at, _ in pak.index):
        out.append("an entry that is not on a longword, as SCU DMA needs")
    # The cartridge reads up to 2 bytes past a stream's end, and none past a table's.
    by_address = {a: (*s, 2) for (_, a), s in streams.items()}
    # $FF is no code, so the first one ends the table.
    by_address |= {
        a + 2: (table, len(table), 0)
        for kind, a in streams
        if kind == "nem"
        for table in [rom[a + 2 : rom.index(0xFF, a + 2) + 1]]
    }
    for a, packed, at, length in pak.index:
        data = pak.data[at : at + length]
        if a in by_address:
            found.add(a)
            want, read, past = by_address[a]
            if data != want or not read - past <= packed <= read:
                out.append(f"stream {a:06X} is not what the cartridge unpacks")
            continue
        raw.append((a, a + length))
        if packed != length or data != rom[a : a + length]:
            out.append(f"{a:06X}+{length} is not the cartridge's")
    out += [f"stream {a:06X} missing" for a in sorted({*by_address} - found)]
    have = merge(raw)
    if size(have) != sum(b - a for a, b in raw):
        out.append("spans overlap")
    out += [f"{x} missing" for x in hexes(without(spans, have))]
    return out + [f"{x} not in the layout" for x in hexes(without(have, spans))]


def check_whole(
    blob: bytes, rom: bytes, streams: Unpacked, budget: Mapping[str, Any]
) -> list[str]:
    """The file for late reads, by a reader of its own: ``streams`` are all that it must
    have. It has no checksum; MANIFEST.BIN has one of the file."""
    out = []
    if len(blob) != budget["whole_file"] or len(blob) % SECTOR:
        out.append(f"{len(blob):,} B, {budget['whole_file']:,} in the budget")
    if blob[: len(rom)] != rom:
        out.append("not the cartridge's bytes")
    index = blob[len(rom) :][: 2 * SECTOR]
    last = blob[len(rom) + 2 * SECTOR :]
    rows = [
        (int.from_bytes(index[i : i + 3], "big"), int.from_bytes(index[i + 3 : i + 6]))
        for i in range(0, len(index) - 5, 6)
    ]
    rows = rows[: next((i for i, r in enumerate(rows) if r[0] == 0xFFFFFF), len(rows))]
    if {*index[6 * len(rows) :]} - {0xFF}:
        out.append("something behind the index")
    if [a for a, _ in rows] != sorted({a for a, _ in rows}):
        out.append("the index is not sorted")
    by_address = {a: s for (_, a), s in streams.items()}
    found = {a for a, _ in rows}
    out += [f"stream {a:06X} missing" for a in sorted({*by_address} - found)]
    out += [f"stream {a:06X} is in no list" for a in sorted(found - {*by_address})]
    end = 0
    for a, at in rows:
        if at != end:
            out.append(f"stream {a:06X} does not follow the one before it")
        length = int.from_bytes(last[at : at + 4], "big")
        packed = int.from_bytes(last[at + 4 : at + 8], "big")
        end = at + 8 + length
        want, read = by_address.get(a, (b"", 0))
        if a in by_address and (
            last[at + 8 : end] != want or not read - 2 <= packed <= read
        ):
            out.append(f"stream {a:06X} is not what the cartridge unpacks")
    if len(last) - end not in range(SECTOR) or {*last[end:]} - {0xFF}:
        out.append("something behind the last stream")
    return out


def check_sizes(
    packs: Mapping[int, spak.Pack],
    sizes: Mapping[int, int],
    layout: Mapping[str, Any],
    name: str,
    budget: Mapping[str, Any],
) -> list[str]:
    """The packs against the budget's figures and the regions."""
    here = layout["editions"][name]
    out = [f"too large: {x}" for x in too_large(sizes, layout["low_wram"])]

    def compare(
        what: str, ids: Sequence[int], payload: int, most: int | None = None
    ) -> None:
        got = sum(e[3] for i in ids if i in packs for e in packs[i].index)
        if got != payload:
            out.append(f"{what}: {got:,} B, {payload:,} in the budget")
        whole = sum(sizes.get(i, 0) for i in ids)
        if most is not None and whole > most:
            out.append(f"{what}: with index {whole:,} B, {most:,} in the budget")

    core = budget["core"]
    compare("core", [CORE], core["bytes"], core["with_index"])
    songs = budget["songs"]
    compare("songs", [SONGS], songs["bytes"], songs["with_index"])
    for player, k in here["players"].items():
        row = budget["players"][player]
        at = PLAYER | int(k, 16)
        compare(player, [at], row["art"] + row["animations"], row["pack"])
    if (lost := size(shape_of(here["in_no_pack"]))) != budget["in_no_pack"]:
        out.append(f"in no pack: {lost:,} B, {budget['in_no_pack']:,} in the budget")
    places = {k: v for k, v in budget["places"].items() if k not in layout["left_out"]}
    if {place_id(x) for x in places} != {i & ~3 for i in sizes if i >= 0x1000}:
        out.append("other places than the budget's")
    for label, row in places.items():
        at = place_id(label)
        parts = [at | p for p in range(4)]
        in_play = [at | p for p in (FIRST, PLAIN, PLAY)]
        parts_of = ("play", "moving_art", "data", "animations", "enemy_art")
        most = row["sum_in_play"]
        compare(f"{label} set-up", [at | SET_UP], row["load"], row["sum"] - most)
        compare(f"{label} streams in play", [at | PLAY], row["play"])
        compare(f"{label} in play", in_play, sum(row[k] for k in parts_of), most)
        first, set_up, rest, streams = (sectors(sizes.get(i, 0)) for i in parts)
        steps = {
            "first": first + set_up,
            "second": rest + streams,
            "in_play": first + rest + streams,
        }
        if first and steps != row.get("two_steps"):
            out.append(f"{label}: two steps {steps}, not {row.get('two_steps')}")
        if not first and "two_steps" in row:
            out.append(f"{label}: not in two steps")
    low = {k: int(v, 16) for k, v in layout["low_wram"].items()}
    for free, one, two in budget["free_with_the_next_section"]:
        in_play = [place_id(one) | p for p in (FIRST, PLAIN, PLAY)]
        ahead = [place_id(two) | p for p in range(4)]
        taken = sum(sectors(sizes.get(i, 0)) for i in [*in_play, *ahead])
        if (left := low["late"] - low["section"] - taken) < free:
            out.append(f"{two} ahead in {one}: {left:,} B free, {free:,} in the budget")
    return out


def check_edition(
    blob: bytes,
    rom: bytes,
    layout: Mapping[str, Any],
    name: str,
    budget: Mapping[str, Any],
    streams: Unpacked,
    code: list[Span],
    songs: int,
    effects: int,
) -> list[str]:
    want = contents(layout, name)
    here = layout["editions"][name]
    try:
        whole = spak.parse(blob)
        parts = {i: whole.data[at : at + n] for i, _, at, n in whole.index}
        packs = {i: spak.parse(b) for i, b in parts.items()}
    except ValueError as exc:
        return [str(exc)]
    out = [f"pack {i:04X} missing" for i in sorted({*want} - {*packs})]
    out += [f"pack {i:04X} not in the layout" for i in sorted({*packs} - {*want})]
    number = EDITIONS[name].number
    if (whole.kind, whole.edition) != (spak.KIND_SOR3, number):
        out.append("not this edition's file")
    if any((whole.data_offset + at) % SECTOR for _, _, at, _ in whole.index):
        out.append("a pack that is not on a sector")
    lists = ("code", "blank", "not_in_packs", "in_no_pack")
    have = shape_of([x for k in lists for x in here[k]])
    for kind, at in here["streams_in_no_place"]:
        a = int(at, 16)
        have.append((a, a + streams[kind, a][1]))
    for i in sorted({*packs} & {*want}):
        if (packs[i].kind, packs[i].edition) != (want[i].kind, number):
            out.append(f"pack {i:04X}: kind or edition")
        mine = {s: streams[s] for s in want[i].streams}
        faults = check_pack(packs[i], rom, mine, want[i].spans)
        out += [f"pack {i:04X}: {x}" for x in faults]
        have += [(a, a + packed) for a, packed, _, _ in packs[i].index]
    if CORE in packs:
        sizes = {i: len(b) for i, b in parts.items()}
        out += check_sizes(packs, sizes, layout, name, budget)
    out += check_sound(packs, rom, songs, effects)
    out += unexplained(rom, here, code)
    gap = hexes(without([(0, len(rom))], merge(have)))
    return out + [f"{x} is in no pack and no list" for x in gap]


def check(
    files: Mapping[str, bytes],
    roms: Mapping[str, bytes],
    layout: Mapping[str, Any],
    budget: Mapping[str, Any],
    unpack: Unpack = unpack,
    play: Play = play,
    code: Code = program_code,
    counts: tuple[int, int, int] = COUNTS,
) -> list[str]:
    """What is wrong with the files, for the cartridges that are there."""
    songs, effects, sounds = counts
    wanted = {f for n in roms for f in EDITIONS[n][1:4]}
    out = [f"{f} missing" for f in sorted(wanted - {*files})]
    out += [f"{f}: no cartridge for it" for f in sorted({*files} - wanted)]
    for name, rom in roms.items():
        file, whole, sfx = EDITIONS[name][1:4]
        figures = budget["editions"][name]
        known = {(s[0], int(s[1], 16)) for s in figures["streams"] if s[3]}
        asked = {s for c in contents(layout, name).values() for s in c[1]}
        lost = layout["editions"][name]["streams_in_no_place"]
        asked |= {(k, int(at, 16)) for k, at in lost}
        streams = unpack(name, rom, sorted(known | asked))
        if whole in files:
            all_of = {s: streams[s] for s in known}
            faults = check_whole(files[whole], rom, all_of, figures)
            out += [f"{whole}: {x}" for x in faults]
        if file in files:
            faults = check_edition(
                files[file],
                rom,
                layout,
                name,
                figures,
                streams,
                code(rom),
                songs,
                effects,
            )
            out += [f"{file}: {x}" for x in faults]
        if sfx in files:
            faults = check_sfx(files[sfx], rom, play(rom, [*samples(rom)]), sounds)
            out += [f"{sfx} ({name}): {x}" for x in faults]
    return out


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("packs", type=Path)
    parser.add_argument(
        "--inputs",
        type=Path,
        default=Path(os.environ.get("SOR_INPUTS", REPO / "local" / "inputs")),
    )
    args = parser.parse_args(argv)
    try:
        roms = cartridges(args.inputs)
    except ValueError as exc:
        print(f"verify_sor3_packs: {exc}", file=sys.stderr)
        return 1
    files = {p.name: p.read_bytes() for p in (args.packs / "SOR3").glob("*")}
    layout = json.loads(LAYOUT.read_text())
    problems = check(files, roms, layout, json.loads(BUDGET.read_text()))
    for line in problems:
        print(line, file=sys.stderr)
    print(
        f"SoR3 packs of {', '.join(roms)}: {len(problems)} problems: "
        + ("FAIL" if problems else "PASS")
    )
    return 1 if problems else 0


if __name__ == "__main__":
    raise SystemExit(main())
