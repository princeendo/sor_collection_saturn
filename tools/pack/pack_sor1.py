"""Build *Streets of Rage* (World)'s Saturn packs from the user's cartridge (M3.1c).

    ./invenv.sh python -m tools.pack.pack_sor1 OUT_DIR [--rom ROM] [--work DIR]

Writes OUT_DIR/SOR1/, OUT_DIR/pack-report-sor1.json and OUT_DIR/pak_check.inc
(the stub SOR1.BIN's load list):

- ``ART.PAK``: every compressed stream, unpacked (stage region). An Enigma map is
  unpacked with an added word of 0; the game adds its own word to each cell;
- ``PLAYERS.PAK``: the three characters' animation art (a player slot);
- ``CORE.PAK``: every other cartridge byte, code included, so a table the
  game reads from its own code is there too (D-124);
- ``SFX.PAK``: the DAC samples, 8-bit PCM. ``effect`` in the report maps a request
  to its entry.

All four stay loaded for the whole game (research/m3.1b-sor1-census.md). Every
stream is also unpacked by the cartridge's own 68000 code
(``sor1_unpack_ref.c``), and the build stops if one byte differs.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import struct
import subprocess
import tempfile
from collections.abc import Sequence
from pathlib import Path
from typing import Any

from tools.pack import enigma, kosinski, nemesis, sor2_dac, spak
from tools.pack.pack_sor2 import KIB, PLAYER_SLOT, STAGE_REGION, sectors, sfx_pack
from tools.pack.render_bgm_streams import tools_dir

REPO = Path(__file__).resolve().parents[2]
LAYOUT = REPO / "tools" / "pack" / "sor1_layout.json"
CORE_BUDGET = 416 * KIB  # SOR_GAME_CORE_PAK_SIZE, sor_game_mem.h
SFX_REQUESTS = range(0x81, 0x92)  # the driver's last number, $DB, posts $91
UNPACK = {"nem": nemesis.unpack, "eni": enigma.unpack, "kos": kosinski.unpack}


def unpack_streams(rom: bytes, streams: Sequence[Sequence[str]]) -> list[spak.Entry]:
    out = []
    for kind, address in streams:
        at = int(address, 16)
        data, packed = UNPACK[kind](rom, at)
        out.append(spak.Entry(at, packed, data))
    return out


def rest(rom: bytes, taken: Sequence[tuple[int, int]]) -> list[spak.Entry]:
    """The cartridge outside the (address, length) ranges, as raw entries."""
    out, at = [], 0
    for start, length in [*sorted(taken), (len(rom), 0)]:
        if start < at:
            raise ValueError(f"${start:06X}: ranges overlap")
        if start > at:
            out.append(spak.Entry(at, start - at, rom[at:start]))
        at = start + length
    return out


def reference(
    rom_path: Path, streams: Sequence[Sequence[str]], routines: Sequence[str] = ()
) -> list[tuple[bytes, int]]:
    """Each stream unpacked by the cartridge's own code, and how many packed bytes
    it read. ``routines``: another game's Nemesis and Enigma routines."""
    mdrt = REPO / "tools" / "host_ref" / "mdrt"
    with tempfile.TemporaryDirectory() as tmp:
        tool = Path(tmp) / "sor1_unpack_ref"
        subprocess.run(
            [
                *("clang", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2"),
                f"-I{mdrt}",
                str(REPO / "tools" / "pack" / "sor1_unpack_ref.c"),
                str(mdrt / "m68k.c"),
                *("-o", str(tool)),
            ],
            check=True,
        )
        blob = subprocess.run(
            [str(tool), str(rom_path), *routines],
            input="".join(f"{k} {a}\n" for k, a in streams).encode(),
            check=True,
            capture_output=True,
        ).stdout
    out, at = [], 0
    while at < len(blob):
        size, packed = struct.unpack_from(">II", blob, at)
        out.append((blob[at + 8 : at + 8 + size], packed))
        at += 8 + size
    return out


def zram_after_boot(rom_path: Path, work: Path) -> bytes:
    """The Z80 RAM once the game has uploaded its program."""
    run, out = work / "zram-run-sor1", work / "zram-sor1.bin"
    shutil.rmtree(run, ignore_errors=True)
    subprocess.run(
        [
            *(str(tools_dir(work) / "run_sound"), "--no-ppm", "--zram-final"),
            *(str(out), "ntsc-u", str(rom_path), str(run), "1200:-"),
        ],
        check=True,
        capture_output=True,
    )
    shutil.rmtree(run, ignore_errors=True)
    return out.read_bytes()


def build(rom_path: Path, out: Path, work: Path) -> dict[str, Any]:
    layout = json.loads(LAYOUT.read_text())
    rom = rom_path.read_bytes()
    if hashlib.sha256(rom).hexdigest() != layout["rom_sha256"]:
        raise ValueError(f"{rom_path}: not the cartridge the layout was made from")
    art = unpack_streams(rom, layout["streams"])
    # The cartridge reads up to 2 bytes past a Nemesis or Enigma stream. A length too
    # long here would take bytes out of CORE.PAK that no other pack holds.
    differ = [
        f"${e.address:06X}"
        for (kind, _), e, (data, packed) in zip(
            layout["streams"],
            art,
            reference(rom_path, layout["streams"]),
            strict=True,
        )
        if e.data != data
        or not packed - (0 if kind == "kos" else 2) <= e.rom_bytes <= packed
    ]
    if differ:
        raise ValueError(f"streams the cartridge unpacks differently: {differ}")
    at, length = int(layout["players"][0], 16), layout["players"][1]
    players = spak.Entry(at, length, rom[at : at + length])
    core = rest(rom, [(e.address, e.rom_bytes) for e in [*art, players]])
    zram = zram_after_boot(rom_path, work)
    plays = [p for r in SFX_REQUESTS if (p := sor2_dac.lookup(zram, rom, r))]
    sfx, sfx_info = sfx_pack(plays)
    if sfx is None:
        raise ValueError(f"SFX.PAK: {sfx_info['error']}")
    packs = {
        "ART.PAK": (spak.build(spak.KIND_STAGE, 0, art), STAGE_REGION),
        "PLAYERS.PAK": (spak.build(spak.KIND_PLAYER, 0, [players]), PLAYER_SLOT),
        "CORE.PAK": (spak.build(spak.KIND_CORE, 0, core), CORE_BUDGET),
        "SFX.PAK": (sfx, sfx_info["bank_limit"]),
    }
    (out / "SOR1").mkdir(parents=True, exist_ok=True)
    rows = {}
    for name, (blob, budget) in packs.items():
        (out / "SOR1" / name).write_bytes(blob)
        rows[name] = {
            "bytes": len(blob),
            "in_sectors": sectors(len(blob)),
            "budget": budget,
            "fits": sectors(len(blob)) <= budget,
            "sha256": hashlib.sha256(blob).hexdigest(),
        }
    load_list = [
        ("ART.PAK", "PAK_STAGE"),
        ("PLAYERS.PAK", "PAK_P1"),
        ("CORE.PAK", "PAK_CORE"),
    ]
    inc = [
        "/* Generated by tools/pack/pack_sor1.py: the stub SOR1.BIN pack check. */",
        "static const pak_check_t k_pak_check[] = {",
        *(f'    {{ "SOR1/{n}", {r}, 1 }},' for n, r in load_list),
        "};",
        "",
    ]
    (out / "pak_check.inc").write_text("\n".join(inc))
    report = {
        "rom_sha256": layout["rom_sha256"],
        "load_list": [{"file": n, "region": r, "first": True} for n, r in load_list],
        "packs": rows,
        "streams": len(art),
        "streams_equal_to_the_cartridge": len(art) - len(differ),
        "core_entries": len(core),
        "sfx": sfx_info,
        "effect": {f"{p.request:02X}": i for i, p in enumerate(plays)},
        "all_fit": all(r["fits"] for r in rows.values()),
    }
    (out / "pack-report-sor1.json").write_text(json.dumps(report, indent=1) + "\n")
    return report


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument(
        "--rom",
        type=Path,
        default=Path(os.environ.get("SOR_INPUTS", REPO / "local" / "inputs"))
        / "streets-of-rage-world.gen",
        help="default: in $SOR_INPUTS or local/inputs",
    )
    parser.add_argument("--work", type=Path, help="default OUT_DIR/work")
    args = parser.parse_args(argv)
    work = args.work or args.out / "work"
    work.mkdir(parents=True, exist_ok=True)
    report = build(args.rom, args.out, work)
    for name, row in report["packs"].items():
        print(f"{name}: {row['in_sectors']} of {row['budget']} B")
    print("pack_sor1: " + ("PASS" if report["all_fit"] else "FAIL"))
    return 0 if report["all_fit"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
