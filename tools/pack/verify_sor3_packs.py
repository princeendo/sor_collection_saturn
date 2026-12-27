"""Read *SoR3*'s packs back and check them (M4.1e-packs, Host tier).

    ./invenv.sh python -m tools.pack.verify_sor3_packs PACK_OUT [--inputs DIR]

PACK_OUT is pack_sor3.py's. For each cartridge in DIR:

- every uncompressed entry equals the cartridge, and every stream what the
  cartridge's own 68000 routine unpacks (``sor1_unpack_ref.c``), not our decoders;
- each pack has the spans and streams of ``sor3_layout.json``, no more and no less,
  and its bytes add up to the budget's (``research/m4.1e-sor3-budget.json``);
- each pack is no larger than the budget's and fits its region, also beside the packs
  that are there with it, and beside the next section read ahead;
- every byte of the cartridge is in a pack, or in the layout's lists of code, blank
  bytes and bytes that belong to no pack;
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
    REST,
    REST_STREAMS,
    SET_UP,
    Z80_HZ,
    cartridges,
    contents,
    place_id,
    samples,
    too_large,
)
from tools.pack.sor3_budget import (
    SECTOR,
    hexes,
    merge,
    sectors,
    shape_of,
    size,
    without,
)

BUDGET = REPO / "research" / "m4.1e-sor3-budget.json"
# The number of samples (M4.1d) and their level: not taken from the packer.
SAMPLES, LEVEL = 44, 5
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


def check_pack(
    pak: spak.Pack, rom: bytes, streams: Unpacked, spans: list[tuple[int, int]]
) -> list[str]:
    """One pack's entries against the cartridge."""
    out, raw, found = [], [], set()
    if any((pak.data_offset + at) % 4 for _, _, at, _ in pak.index):
        out.append("an entry that is not on a longword, as SCU DMA needs")
    by_address = {a: s for (_, a), s in streams.items()}
    for a, packed, at, length in pak.index:
        data = pak.data[at : at + length]
        if a in by_address:
            found.add(a)
            want, read = by_address[a]
            # The cartridge reads up to 2 bytes past a stream's end.
            if data != want or not read - 2 <= packed <= read:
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
    for player, k in here["players"].items():
        row = budget["players"][player]
        at = PLAYER | int(k, 16)
        compare(player, [at], row["art"] + row["animations"], row["pack"])
    lost = {(k, a) for k, a in here["streams_in_no_place"]}
    unpacked = sum(s[3] for s in budget["streams"] if (s[0], s[1]) in lost)
    compare("in no pack", [REST], budget["in_no_pack"])
    compare("streams in no place", [REST_STREAMS], unpacked)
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
        if (left := low["end"] - low["section"] - taken) < free:
            out.append(f"{two} ahead in {one}: {left:,} B free, {free:,} in the budget")
    return out


def check_edition(
    blob: bytes,
    rom: bytes,
    layout: Mapping[str, Any],
    name: str,
    budget: Mapping[str, Any],
    streams: Unpacked,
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
    have = [*shape_of([*here["code"], *here["blank"], *here["not_in_packs"]])]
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
    gap = hexes(without([(0, len(rom))], merge(have)))
    return out + [f"{x} is in no pack and no list" for x in gap]


def check(
    files: Mapping[str, bytes],
    roms: Mapping[str, bytes],
    layout: Mapping[str, Any],
    budget: Mapping[str, Any],
    unpack: Unpack = unpack,
    play: Play = play,
    count: int = SAMPLES,
) -> list[str]:
    """What is wrong with the files, for the cartridges that are there."""
    wanted = {f for n in roms for f in (EDITIONS[n].file, EDITIONS[n].sfx)}
    out = [f"{f} missing" for f in sorted(wanted - {*files})]
    out += [f"{f}: no cartridge for it" for f in sorted({*files} - wanted)]
    for name, rom in roms.items():
        file, sfx = EDITIONS[name].file, EDITIONS[name].sfx
        if file in files:
            asked = sorted({s for c in contents(layout, name).values() for s in c[1]})
            streams = unpack(name, rom, asked)
            figures = budget["editions"][name]
            faults = check_edition(files[file], rom, layout, name, figures, streams)
            out += [f"{file}: {x}" for x in faults]
        if sfx in files:
            faults = check_sfx(files[sfx], rom, play(rom, [*samples(rom)]), count)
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
