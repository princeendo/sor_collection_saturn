"""Build *Streets of Rage 3* / *Bare Knuckle III*'s Saturn packs (M4.1e-packs).

    ./invenv.sh python -m tools.pack.pack_sor3 OUT_DIR [--inputs DIR]

Any one, two or three of the USA, Japan and Europe cartridges in DIR
(``$SOR_INPUTS`` or ``local/inputs``) are enough. ``rom_catalog.py`` finds them by
content, and each gives, from ``sor3_layout.json``, in OUT_DIR/SOR3/:

- ``US.PAK``, ``JP.PAK`` or ``EU.PAK``: all the edition's packs in one file, each an
  SPAK of its own on a sector. The file is an SPAK too: its index has each pack's id
  instead of a cartridge address. One file, because the disc's file table
  (``sat_pak.h``) and MANIFEST.BIN (8 KiB) have no room for so many packs;
- ``US_ALL.PAK``, ``JP_ALL.PAK`` or ``EU_ALL.PAK``: the edition's whole data, for late
  reads of what no open pack has (the budget's record, section 8). No SPAK: the
  cartridge as it is; the streams' index in two sectors, 3 B address and 3 B offset in
  the last part for each, sorted, then $FF; and each stream unpacked behind 4 B with its
  unpacked and 4 B with its packed size. The last sector is filled up with $FF;
- ``SFX.PAK`` (USA and Europe, the same bytes) or ``SFX_JP.PAK``: the 44 samples, 8-bit
  PCM, in the order of their numbers. ``effect`` in OUT_DIR/pack-report-sor3.json maps
  a number (request ``$2xx``) to its entry. The white noise is not in it: the Saturn
  code makes it.

Ids (hexadecimal): 0000 the core; 01kk the player of kind kk; 0300 all songs, for
``Synthesized`` alone; and for a place 1sxp section x of stage s, 2sxp its demo, 3mmp
screen mode mm, where p is

    0  plain data read with the set-up's streams (only a place loaded in two steps)
    1  the streams of the set-up       2  everything else that is uncompressed
    3  the streams used in play

The packs with streams have kind "stage", the uncompressed ones "object", "player" or
"core", as ``sor2_data.c`` tells them apart. A Nemesis stream has a second entry at its
address + 2: its code table as the cartridge has it. The original unpacks it to
``$FFF800``, where the game reads it, so the C does too (research/m4.2e-nemesis.md).

For the loader: give ``sat_spak_open_index`` the whole file's size, though only the
first two sectors are in memory, and look a pack up with ``sat_spak_entry``. For an id
that is not there ``sat_spak_lookup`` gives the pack before it. The core has the sound
driver's tables, its table of requests and its effects. The songs go into the stream's
ring once the stream has stopped (the layout's note).

Nothing is written unless every pack fits its region.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sys
import zipfile
from collections.abc import Mapping, Sequence
from pathlib import Path
from typing import Any, NamedTuple

from tools.pack import enigma, nemesis, rom_catalog, sfx_pak, spak
from tools.pack.pack_sor2 import VOICE_LEVEL
from tools.pack.sor3_budget import RING, SECTOR, Span, merge, sectors, shape_of

REPO = Path(__file__).resolve().parents[2]
LAYOUT = REPO / "tools" / "pack" / "sor3_layout.json"


class Edition(NamedTuple):
    number: int  # in a pack's header
    file: str
    whole: str
    sfx: str
    sha256: str


EDITIONS = {
    "us": Edition(0, "US.PAK", "US_ALL.PAK", "SFX.PAK", rom_catalog.SOR3_USA),
    "jp": Edition(1, "JP.PAK", "JP_ALL.PAK", "SFX_JP.PAK", rom_catalog.SOR3_JP),
    "eu": Edition(2, "EU.PAK", "EU_ALL.PAK", "SFX.PAK", rom_catalog.SOR3_EU),
}
CORE, PLAYER, SONGS = 0x0000, 0x0100, 0x0300
FIRST, SET_UP, PLAIN, PLAY = range(4)  # a place's packs
TWO_STEPS = ("2.2",)  # the layout's note
TABLE_MAX = 160  # of a stream's code table; sor3_late.c reads so many
MASK0 = 0x60D8  # the word before the Enigma routine's masks, in all three (M4.1a)


class Contents(NamedTuple):
    kind: int
    streams: list[tuple[str, int]]  # "nem" or "eni", address
    spans: list[Span]


def place_id(label: str) -> int:
    what, _, where = label.rpartition(" ")
    if what == "mode":
        return 0x3000 | int(where, 16) << 4
    stage, section = where.split(".")
    return {"": 0x1000, "demo": 0x2000}[what] | int(stage) << 8 | int(section) << 4


def contents(layout: Mapping[str, Any], name: str) -> dict[int, Contents]:
    """What the layout puts into each pack of an edition."""
    here = layout["editions"][name]
    tables = {k: t for key, t in here["kinds"].items() for k in key.split()}

    def plain(kind: int, *spans: str) -> Contents:
        return Contents(kind, [], merge(shape_of(spans)))

    def of(kinds: Sequence[str], *parts: str) -> list[str]:
        return [x for k in kinds for part in parts for x in tables[k][part]]

    out = {
        CORE: plain(spak.KIND_CORE, *here["core"]),
        SONGS: plain(spak.KIND_OBJECT, *here["songs"]),
    }
    for k in here["players"].values():
        spans = of([k], "art", "animations")
        out[PLAYER | int(k, 16)] = plain(spak.KIND_PLAYER, *spans)
    for label, place in here["places"].items():
        if label in layout["left_out"]:
            continue
        streams: dict[int, list[tuple[str, int]]] = {SET_UP: [], PLAY: []}
        for kind in ("nem", "eni"):
            for a in place[kind]:
                part = PLAY if a in place["in_play"] else SET_UP
                streams[part].append((kind, int(a, 16)))
        spans = [*place["other_art"], *of(place.get("kinds", []), "art", "animations")]
        spans += of(place.get("animations_of", []), "animations")
        two_steps = label in TWO_STEPS
        parts = {p: Contents(spak.KIND_STAGE, s, []) for p, s in streams.items()}
        parts[PLAIN] = plain(
            spak.KIND_OBJECT, *spans, *([] if two_steps else place["data"])
        )
        if two_steps:
            parts[FIRST] = plain(spak.KIND_OBJECT, *place["data"])
        at = place_id(label)
        out |= {at | p: c for p, c in parts.items() if c.streams or c.spans}
    return {i: c for i, c in out.items() if c.streams or c.spans}


def too_large(sizes: Mapping[int, int], low_wram: Mapping[str, str]) -> list[str]:
    """The packs (by id, bytes) that do not fit the layout's regions of Low WRAM, the
    section's without the slots of late reads at its end, or the songs the ring."""
    at = {k: int(v, 16) for k, v in low_wram.items()}
    slot = min(at["player 2"] - at["player 1"], at["core"] - at["player 2"])
    core, section = at["section"] - at["core"], at["late"] - at["section"]
    needs = {f"{i:04X}": (sectors(n), slot) for i, n in sizes.items() if i >> 8 == 1}
    needs["0000"] = sectors(sizes[CORE]), core
    needs[f"{SONGS:04X}"] = sectors(sizes.get(SONGS, 0)), RING
    for place in sorted({i & ~3 for i in sizes if i >= 0x1000}):
        parts = [sectors(sizes.get(place | p, 0)) for p in range(4)]
        first, set_up, plain, play = parts
        # In two steps the set-up's streams are gone before the rest is read.
        most = max(set_up, plain + play) if first else set_up + plain + play
        needs[f"{place:04X}"] = first + most, section
    return [
        f"{i}: {n:,} B in whole sectors, {room:,} B there"
        for i, (n, room) in needs.items()
        if n > room
    ]


def unpack(rom: bytes, kind: str, a: int) -> tuple[bytes, int]:
    """A stream's bytes, and how many it takes in the cartridge."""
    if kind == "nem":
        return nemesis.unpack(rom, a)
    return enigma.unpack(rom, a, mask0=MASK0)


def pack(rom: bytes, edition: int, what: Contents) -> bytes:
    entries = [spak.Entry(a, b - a, rom[a:b]) for a, b in what.spans]
    for kind, a in what.streams:
        data, packed = unpack(rom, kind, a)
        entries.append(spak.Entry(a, packed, data))
        if kind == "nem":
            table = nemesis.code_table(rom, a)
            entries.append(spak.Entry(a + 2, len(table), table))
    return spak.build(what.kind, edition, entries)


def edition_file(rom: bytes, layout: Mapping[str, Any], name: str) -> bytes:
    if hashlib.sha256(rom).hexdigest() != layout["editions"][name]["rom_sha256"]:
        raise ValueError(f"{name}: not the cartridge the layout was made from")
    number = EDITIONS[name].number
    packs = {i: pack(rom, number, c) for i, c in contents(layout, name).items()}
    if large := too_large({i: len(b) for i, b in packs.items()}, layout["low_wram"]):
        raise ValueError(f"{name}: too large: {large}")
    entries = [spak.Entry(i, len(b), b) for i, b in packs.items()]
    return spak.build(spak.KIND_SOR3, number, entries, SECTOR, SECTOR)


def whole_file(rom: bytes, layout: Mapping[str, Any], name: str) -> bytes:
    """The cartridge, and every stream that the layout names, unpacked."""
    here = layout["editions"][name]
    places = here["places"].values()
    streams = {(int(a, 16), k) for p in places for k in ("nem", "eni") for a in p[k]}
    streams |= {(int(a, 16), k) for k, a in here["streams_in_no_place"]}
    index, last = b"", bytearray()
    for a, kind in sorted(streams):
        if kind == "nem" and (n := len(nemesis.code_table(rom, a))) > TABLE_MAX:
            raise ValueError(f"stream {a:06X}: a code table of {n} B")
        data, packed = unpack(rom, kind, a)
        index += a.to_bytes(3, "big") + len(last).to_bytes(3, "big")
        last += len(data).to_bytes(4, "big") + packed.to_bytes(4, "big") + data
    if len(rom) % SECTOR or len(index) > 2 * SECTOR:
        raise ValueError(f"{name}: the cartridge or the streams' index")
    out = rom + index.ljust(2 * SECTOR, b"\xff") + last
    return out.ljust(sectors(len(out)), b"\xff")


# ------------------------------------------------------------------ the samples

STEPS = (0, 0, 1, 2, 6, 12, 24, 48, 96, -96, -48, -24, -12, -6, -2, -1)
Z80_HZ = 53_693_175 / 15
# T-states of a half byte that is a step, and of a 0, which writes three times. Means of
# all samples in both sets, played alone (tools/audio/sor3_sound_log.c).
STEP_T, REPEAT_T = 345, 860


def samples(rom: bytes) -> dict[int, bytes]:
    """Every sample by its number, packed (M4.1d, section 3)."""
    out = {}
    for n in range(0x60):
        bank = 0x1D0000 + (n >> 4) * 0x8000
        entry = bank + 4 * (n & 15)
        at, length = (int.from_bytes(rom[entry + i :][:2], "little") for i in (0, 2))
        if at:
            out[n] = rom[bank + at - 0x8000 :][:length]
    return out


def decode(data: bytes) -> tuple[bytes, int]:
    """The bytes that the DAC gets, and their mean rate."""
    value, step, repeats, out = 0x80, 0, 0, bytearray()
    halves = [h for b in data for h in (b >> 4, b & 15)]
    for h in halves:
        if h:
            step = STEPS[h]
        else:
            repeats += 1
        for _ in range(1 if h else 3):
            value = (value + step) & 0xFF
            out.append(value)
    states = STEP_T * (len(halves) - repeats) + REPEAT_T * repeats
    return bytes(out), round(Z80_HZ * len(out) / states)


def sfx_file(rom: bytes) -> bytes:
    effects = []
    for data in samples(rom).values():
        played, rate = decode(data)
        pcm = bytes(v ^ 0x80 for v in played)
        effects.append(sfx_pak.Sfx(pcm, rate, level=VOICE_LEVEL))
    return sfx_pak.build(effects)


# ------------------------------------------------------------------- the build


def cartridges(inputs: Path) -> dict[str, bytes]:
    """The SoR3 cartridges in a folder, by edition."""
    found = rom_catalog.scan(inputs)
    out = {}
    for name, edition in EDITIONS.items():
        if edition.sha256 not in found:
            continue
        source = found[edition.sha256].path
        if inside := re.fullmatch(
            r"(.*?\.zip):(.*)", source, re.IGNORECASE | re.DOTALL
        ):
            with zipfile.ZipFile(REPO / inside[1]) as z:
                out[name] = z.read(inside[2])
        else:
            out[name] = (REPO / source).read_bytes()
    if not out:
        raise ValueError(
            f"no Streets of Rage 3 or Bare Knuckle III cartridge in {inputs}: no file "
            "there has the SHA-256 of the USA, Japan or Europe one "
            "(references/source_inventory.json)"
        )
    return out


def build(roms: Mapping[str, bytes], layout: Mapping[str, Any]) -> dict[str, bytes]:
    """The files of the editions in ``roms``."""
    out: dict[str, bytes] = {}
    for name, rom in roms.items():
        out[EDITIONS[name].file] = edition_file(rom, layout, name)
        out[EDITIONS[name].whole] = whole_file(rom, layout, name)
        sfx = sfx_file(rom)
        if out.setdefault(EDITIONS[name].sfx, sfx) != sfx:
            raise ValueError(f"{name}: other samples than the USA's")
    return out


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("out", type=Path)
    parser.add_argument(
        "--inputs",
        type=Path,
        default=Path(os.environ.get("SOR_INPUTS", REPO / "local" / "inputs")),
    )
    args = parser.parse_args(argv)
    try:
        roms = cartridges(args.inputs)
        files = build(roms, json.loads(LAYOUT.read_text()))
        # Not into an older set: an edition that is gone would stay on the disc.
        (args.out / "SOR3").mkdir(parents=True)
    except (ValueError, FileExistsError) as exc:
        print(f"pack_sor3: {exc}", file=sys.stderr)
        return 1
    for file, blob in files.items():
        (args.out / "SOR3" / file).write_bytes(blob)
    effects = {f"{n:02X}": i for i, n in enumerate(samples(next(iter(roms.values()))))}
    report = {
        "cartridges": {n: EDITIONS[n].sha256 for n in roms},
        "layout_sha256": hashlib.sha256(LAYOUT.read_bytes()).hexdigest(),
        "files": {
            file: {"bytes": len(b), "sha256": hashlib.sha256(b).hexdigest()}
            for file, b in files.items()
        },
        "effect": effects,
    }
    (args.out / "pack-report-sor3.json").write_text(json.dumps(report, indent=1) + "\n")
    for name in EDITIONS:
        print(f"{name}: {'packed' if name in roms else 'no cartridge, left out'}")
    for file, blob in files.items():
        print(f"SOR3/{file}: {len(blob):,} B")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
