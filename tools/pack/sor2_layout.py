"""Write ``tools/pack/sor2_layout.json``: what each Streets of Rage 2 pack
holds, as cartridge addresses (M2.1b).

The layout comes from the M2.1a census runs (``tools/pack/sor2_census.sh``),
which need the untracked routes; the layout itself is addresses and lengths
only, so it is committed and ``pack_sor2.py`` builds every pack from the
cartridge alone.

- Player and object packs: the art table (DMA source register blocks) and
  every art block it points at. A block's length is the one a run DMA'd, or
  the distance to the next table target when that is no more than
  ``MAX_ART_BLOCK``; otherwise (13 blocks, M2.1a) the smaller of that
  distance and the larger of ``MAX_ART_BLOCK`` and the census estimate
  (the table's longest DMA'd block), so the pack holds at least the census
  estimate. Blocks closer than ``MERGE_GAP`` bytes share
  one index entry, the gap bytes included.
- Stage packs: the LZ streams each stage unpacks after the menus; streams
  three or more stages load go to ``COMMON.PAK``, streams loaded in the
  menus to ``MENU.PAK`` (with a copy of the streams every Duel loads,
  ``DUEL_LZ``), the streams a set-up unpacks before it writes the stage
  word to ``COMMON.PAK`` too (``SETUP_LZ``), streams the ending loads to
  ``ENDING.PAK``. Object packs per stage section (``$FC44``).
- ``CORE``: every byte not attributed to code, graphics, sound or fill, or
  read as data on the routes, plus the sound sequence data (less the Z80
  program, ``Z80_PROGRAM``), graphics DMA'd
  from outside the art tables and LZ streams, data reads of graphics
  bytes (the census's conservative upper bound without its estimate term)
  and data reads of code bytes (M2.2c-host).

    ./invenv.sh python -m tools.pack.sor2_layout ROM CENSUS_DIR [OUT.json] \
        [--m22a M22A_DIR]

Since M2.2a the committed layout uses the M2.1a census runs and the twelve
M2.2a routes (``tools/decomp/sor2_m22a.sh``): those reach the ending, whose
LZ streams (unpacked past Stage 8 after a run has played Stage 8) go to
``ENDING.PAK``, and give exact lengths for two art blocks M2.1a bounded.
"""

from __future__ import annotations

import argparse
import hashlib
import json
from collections.abc import Sequence
from pathlib import Path
from typing import Any

from tools.pack import sor2_census as census

REPO = Path(__file__).resolve().parents[2]
LAYOUT = REPO / "tools" / "pack" / "sor2_layout.json"
RUNS = ("all-brawl", "all-air", "all-grapple", "char0", "char1", "char2", "char3")
MERGE_GAP = 16  # an index entry costs 16 bytes
# The Z80 program the sound driver's reset copies to Z80 RAM ($040D80): the
# Saturn has no Z80, so the native driver skips the copy when CORE lacks it
# (High WRAM plan, M2.3-audio; 8 KiB).
Z80_PROGRAM = (0x0559C2, 0x2000)
# Every Duel unpacks these Stage 1 streams with its stage's: MENU.PAK holds
# a copy (every stage reads them too, SETUP_LZ below), and a Duel needs
# MENU and STG<n> only (INV-005 recommendation 1; 720 bytes).
DUEL_LZ = (0x1BBE80,)


def copy_duel_streams(stages: list[dict[str, Any]], menu: list[list[Any]]) -> None:
    for st in stages:
        menu += [x for x in st["lz"] if int(x[0], 16) in DUEL_LZ and x not in menu]
    menu.sort(key=lambda x: int(x[0], 16))


# The HUD tiles that a stage's and the demo's set-up ($007BD8, $005E74) unpack
# before they write the stage word $FFFC42: it still names the last game's
# stage, so every stage's packs must hold them (M2.3-demo-halt), not Stage 1's.
SETUP_LZ = (0x1BBE80,)


def move_setup_streams(stages: list[dict[str, Any]], common: list[list[Any]]) -> None:
    for st in stages:
        moved = [x for x in st["lz"] if int(x[0], 16) in SETUP_LZ]
        st["lz"] = [x for x in st["lz"] if x not in moved]
        common += [x for x in moved if x not in common]
    common.sort(key=lambda x: int(x[0], 16))


def merge(
    ranges: Sequence[tuple[int, int]], gap: int = MERGE_GAP
) -> list[tuple[int, int]]:
    """Union of (start, length) ranges, joining any closer than ``gap``."""
    out: list[list[int]] = []
    for start, length in sorted(ranges):
        end = start + length
        if out and start <= out[-1][1] + gap:
            out[-1][1] = max(out[-1][1], end)
        else:
            out.append([start, end])
    return [(a, b - a) for a, b in out]


def block_length(
    t: int, lengths: dict[int, tuple[int, str]], every: list[int]
) -> tuple[int, str]:
    length, how = lengths[t]
    if how != "estimate":
        return length, how
    later = [x for x in every if x > t]
    gap = later[0] - t if later else census.MAX_ART_BLOCK
    return min(gap, max(length, census.MAX_ART_BLOCK)), "bound"


def h(x: int) -> str:
    return f"{x:06X}"


def layout(rom: bytes, runs: Sequence[census.Run]) -> dict[str, Any]:
    detail: dict[str, Any] = {}
    report = census.census(rom, runs, detail=detail)
    tables = {t.first: t for t in detail["tables"]}
    every = sorted({x for t in detail["tables"] for x in t.targets})

    def art(first: int) -> dict[str, Any]:
        table = tables[first]
        blocks = [
            (t, *block_length(t, detail["lengths"], every)) for t in table.targets
        ]
        return {
            "table": [h(table.first), table.table_bytes],
            "ranges": [[h(a), n] for a, n in merge([(t, n) for t, n, _ in blocks])],
            "blocks": len(blocks),
            "bounded_blocks": [h(t) for t, _, how in blocks if how == "bound"],
        }

    players = {name: art(first) for first, name in census.PLAYER_TABLES.items()}
    object_firsts = sorted({f for s in detail["stages"] for f in s.object_tables})
    objects = {
        f"OBJ{i + 1}": {"first": h(f), **art(f)} for i, f in enumerate(object_firsts)
    }
    name_of = {f: f"OBJ{i + 1}" for i, f in enumerate(object_firsts)}

    def streams(d: dict[int, tuple[int, int, int]]) -> list[list[Any]]:
        return [[h(src), h(dst)] for src, (_, _, dst) in sorted(d.items())]

    stages = [
        {
            "stage": s.stage,
            "lz": streams(s.lz_streams),
            "sections": {
                str(sec): [name_of[f] for f in fs]
                for sec, fs in s.object_sections.items()
            },
        }
        for s in detail["stages"]
    ]
    menu_lz = streams(detail["menu_lz"])
    copy_duel_streams(stages, menu_lz)
    common_lz = streams(detail["common_streams"])
    move_setup_streams(stages, common_lz)
    sets = detail["core_sets"]
    core_set = (
        sets["high"]
        | sets["sound_sequence"]
        | sets["dma_other"]
        | sets["read_graphics"]
        | sets["read_code"]
    ) - census.ByteSet.from_ranges(len(rom), [Z80_PROGRAM])
    core = merge(core_set.ranges())
    return {
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "note": (
            "Generated by tools/pack/sor2_layout.py from the M2.1a census runs "
            "and the M2.2a routes; addresses only."
        ),
        "merge_gap": MERGE_GAP,
        "players": players,
        "objects": objects,
        "stages": stages,
        "common_lz": common_lz,
        "menu_lz": menu_lz,
        "ending_lz": streams(
            {s: v for s, v in detail["ending_lz"].items() if s not in detail["menu_lz"]}
        ),
        "core": {
            "exact_bytes": core_set.count(),
            "ranges": [f"{a:06X}+{n:X}" for a, n in core],
        },
        "census_verdict": report["verdict"],
    }


def load_runs(rom: bytes, census_dir: Path) -> list[census.Run]:
    return [census.load_run(census_dir / name, len(rom)) for name in RUNS]


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("rom", type=Path)
    ap.add_argument("census_dir", type=Path)
    ap.add_argument("out", type=Path, nargs="?", default=LAYOUT)
    ap.add_argument(
        "--m22a",
        type=Path,
        help="tools/decomp/sor2_m22a.sh OUT_DIR: add its twelve routes",
    )
    args = ap.parse_args(argv)
    rom = args.rom.read_bytes()
    runs = load_runs(rom, args.census_dir)
    if args.m22a is not None:
        from tools.decomp.sor2_m22a import ROUTES

        runs += [census.load_run(args.m22a / name, len(rom)) for name in ROUTES]
    out = layout(rom, runs)
    args.out.write_text(json.dumps(out, indent=1) + "\n")
    print(
        f"{args.out}: {len(out['core']['ranges'])} CORE ranges, "
        f"{out['core']['exact_bytes']} B exact"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
