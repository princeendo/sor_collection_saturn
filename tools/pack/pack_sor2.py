"""Offline Streets of Rage 2 packer (M2.1b, master plan §2.2, §3.2, §5.1).

Builds ``OUT/SOR2/*.PAK`` from the user's cartridges in ``local/inputs/``
(found by ``rom_catalog.py``) and ``tools/pack/sor2_layout.json``:

- ``P_AXEL/MAX/BLAZE/SKATE.PAK``: the art table and art blocks (Genesis 4bpp
  tiles, which VDP1 4bpp patterns take unchanged, M2.1a);
- ``OBJ1..7.PAK``: the seven ``$AA00`` object art sets, the same way;
- ``STG1..8.PAK``: each stage's LZ streams, unpacked (``sor2_lz.py``);
  ``COMMON.PAK`` the streams three or more stages load, ``MENU.PAK`` the
  streams the menus load, ``ENDING.PAK`` the streams the ending loads after
  Stage 8 (into the stage region, Stage 8's packs freed);
- ``CORE_US.PAK``: the cartridge's data ranges (``sor2_layout.py``), raw;
  ``CORE_JP.PAK`` the same ranges in the JP/EU cartridge through an address
  map (Unverified: no code reads it yet);
- ``SFX.PAK``: every DAC sample the driver's tables name, as signed 8-bit
  PCM at its mean write rate (``sor2_dac.py``).

Every pack is checked against its §3.2 budget as the Saturn reads it (whole
2,048-byte sectors): 160 KiB a player slot; per stage, the base pack,
``COMMON.PAK`` and the object packs of the two consecutive object-showing
sections that take the most (three reported); 328 KiB ``CORE``
(``SOR_GAME_CORE_PAK_SIZE``); 352 KiB SFX bank; the 4 MiB cartridge cache. A
failed check is reported and the exit status is 1; the packs that were built
stay written.

    ./invenv.sh python -m tools.pack.pack_sor2 OUT_DIR [--check CENSUS_DIR]

Test knobs (the gate's failure case): ``--data-align 2048`` starts each
pack's data on a sector, ``--player-art worst`` packs a player's whole art
range with its holes (the M2.1a worst case), ``--grow NAME=BYTES`` appends
bytes to a pack's data.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
from collections.abc import Sequence
from pathlib import Path
from typing import Any

from tools.pack import render_bgm_streams, rom_catalog, sfx_pak, sor2_dac, sor2_lz, spak

REPO = Path(__file__).resolve().parents[2]
LAYOUT = REPO / "tools" / "pack" / "sor2_layout.json"
KIB = 1024
SECTOR = 2048
PLAYER_SLOT = 160 * KIB
STAGE_REGION = 508 * KIB


def core_array_bytes() -> int:
    """``SOR_GAME_CORE_PAK_SIZE`` for *SoR2* (``g_core_pak``), read from the header."""
    text = (REPO / "src" / "common" / "sor_game_mem.h").read_text()
    m = re.search(r"#define SOR_GAME_CORE_PAK_SIZE \((\d+)u \* (\d+)u\)", text)
    if m is None:
        raise ValueError("Cannot read SOR_GAME_CORE_PAK_SIZE from sor_game_mem.h")
    return int(m.group(1)) * int(m.group(2))


CORE_ARRAY = core_array_bytes()
CART_CACHE = 4096 * KIB
ED_US, ED_JP = 0, 1


def sectors(n: int) -> int:
    return -(-n // SECTOR) * SECTOR


def h(x: int) -> str:
    return f"${x:06X}"


# ------------------------------------------------------------------ packs


def art_pack(
    rom: bytes, spec: dict[str, Any], kind: int, worst: bool, **kw: Any
) -> bytes:
    table_at, table_bytes = int(spec["table"][0], 16), spec["table"][1]
    ranges = [(int(a, 16), n) for a, n in spec["ranges"]]
    if worst:  # one range from the first block to the last block's end, holes included
        start = min(a for a, _ in ranges)
        end = max(a + n for a, n in ranges)
        ranges = [(start, end - start)]
    entries = [
        spak.Entry(table_at, table_bytes, rom[table_at : table_at + table_bytes])
    ]
    entries += [spak.Entry(a, n, rom[a : a + n]) for a, n in ranges]
    return spak.build(kind, ED_US, entries, **kw)


def lz_pack(
    rom: bytes, streams: Sequence[Sequence[str]], kind: int, **kw: Any
) -> bytes:
    entries = []
    for src, _dst in streams:
        a = int(src, 16)
        data, packed = sor2_lz.unpack(rom, a)
        entries.append(spak.Entry(a, packed, data))
    return spak.build(kind, ED_US, entries, **kw)


def core_ranges(layout: dict[str, Any]) -> list[tuple[int, int]]:
    out = []
    for r in layout["core"]["ranges"]:
        a, n = r.split("+")
        out.append((int(a, 16), int(n, 16)))
    return out


def core_pack(
    rom: bytes, ranges: Sequence[tuple[int, int]], edition: int, **kw: Any
) -> bytes:
    return spak.build(
        spak.KIND_CORE,
        edition,
        [spak.Entry(a, n, rom[a : a + n]) for a, n in ranges],
        **kw,
    )


# ------------------------------------------------------- JP/EU address map


def address_map(
    us: bytes, jp: bytes, step: int = 256, width: int = 32, reach: int = 0x10000
) -> list[tuple[int, int]]:
    """(USA address, JP shift) anchors: a ``width``-byte window every ``step``
    bytes found once in the JP/EU cartridge within ``reach`` of the shift
    before it. Windows of one repeated byte are skipped."""
    anchors: list[tuple[int, int]] = []
    shift = 0
    for a in range(0, len(us) - width, step):
        w = us[a : a + width]
        if w.count(w[0]) == width:
            continue
        lo = max(0, a + shift - reach)
        k = jp.find(w, lo, a + shift + reach + width)
        if k < 0 or jp.find(w, k + 1, a + shift + reach + width) >= 0:
            continue
        shift = k - a
        anchors.append((a, shift))
    return anchors


def map_ranges(
    us: bytes, jp: bytes, ranges: Sequence[tuple[int, int]]
) -> tuple[list[tuple[int, int]], dict[str, int]]:
    """The USA ranges at their JP/EU addresses: each takes the shift of the
    nearest anchor at or before it. Also counts the bytes that then differ."""
    import bisect

    anchors = address_map(us, jp)
    keys = [a for a, _ in anchors]
    out, differ, unmapped = [], 0, 0
    for a, n in ranges:
        i = bisect.bisect_right(keys, a) - 1
        if i < 0:
            unmapped += n
            shift = 0
        else:
            shift = anchors[i][1]
        b = a + shift
        if not b >= 0 and b + n <= len(jp):
            unmapped += n
            b = a
        differ += sum(
            1 for x, y in zip(us[a : a + n], jp[b : b + n], strict=False) if x != y
        )
        out.append((b, n))
    return out, {
        "anchors": len(anchors),
        "bytes_differing": differ,
        "bytes_unmapped": unmapped,
    }


# ----------------------------------------------------------------- SFX


def zram_after_boot(rom_path: Path, work: Path, region: str | None = None) -> bytes:
    """The Z80 RAM once the game has reached Stage 1 (the BGM route)."""
    game = json.loads(render_bgm_streams.TABLES.read_text())["sor2"]
    region = region or game["region"]
    bin_dir = render_bgm_streams.tools_dir(work)
    run = work / "zram-run"
    out = work / "zram.bin"
    shutil.rmtree(run, ignore_errors=True)
    subprocess.run(
        [
            str(bin_dir / "run_sound"),
            "--no-ppm",
            "--zram-final",
            str(out),
            region,
            str(rom_path),
            str(run),
            *game["route"].split(),
            "200:-",
        ],
        check=True,
        capture_output=True,
    )
    shutil.rmtree(run, ignore_errors=True)
    return out.read_bytes()


def sfx_samples(rom: bytes, zram: bytes) -> list[sor2_dac.Play]:
    """Every request the driver's tables name: $81 up to the first banked
    request ($8A on) whose entry is empty (past the table's end)."""
    plays = []
    for r in range(sor2_dac.REQUEST_FIRST, 0x100):
        p = sor2_dac.lookup(zram, rom, r)
        if p is None and r >= sor2_dac.REQUEST_FIRST + sor2_dac.BANKED_FIRST:
            break
        if p is not None:
            plays.append(p)
    return plays


VOICE_LEVEL = 5  # SCSP direct send level, 7 is unity, each step -6 dB


def sfx_pack(plays: Sequence[sor2_dac.Play]) -> tuple[bytes | None, dict[str, Any]]:
    effects, rows = [], []
    unique: dict[bytes, int] = {}
    for p in plays:
        values = [v for v, _ in sor2_dac.writes(p)]
        _, rate = sor2_dac.to_pcm(sor2_dac.writes(p))
        pcm = bytes((v - 128) & 0xFF for v in values)
        unique.setdefault(pcm, len(pcm))
        # Level 5 (-12 dB), as ym_scsp's FM and DAC: the YM2612 DAC stands in for one
        # 9-bit FM channel, so a full-scale voice is as loud as one full FM channel.
        effects.append(sfx_pak.Sfx(pcm, rate, level=VOICE_LEVEL))
        rows.append(
            {
                "request": f"${p.request:02X}",
                "source": h(p.rom) if p.rom is not None else "Z80 RAM",
                "dpcm_bytes": p.length,
                "samples": len(pcm),
                "rate_hz": rate,
            }
        )
    info = {
        "effects": len(effects),
        "unique_samples": len(unique),
        "pcm_bytes": sum(unique.values()),
        "bank_limit": sfx_pak.MAX_DATA,
        "rows": rows,
    }
    try:
        return sfx_pak.build(effects), info
    except ValueError as exc:
        info["error"] = str(exc)
        return None, info


# ------------------------------------------------------------- the build


def build(
    out: Path,
    us_path: Path,
    jp_path: Path | None,
    layout: dict[str, Any],
    work: Path,
    data_align: int = 4,
    player_art: str = "exact",
    grow: dict[str, int] | None = None,
    sfx_rom: Path | None = None,
    sfx_region: str | None = None,
) -> dict[str, Any]:
    us = us_path.read_bytes()
    if hashlib.sha256(us).hexdigest() != layout["rom_sha256"]:
        raise ValueError(f"{us_path}: not the cartridge the layout was made from")
    grow = grow or {}
    kw = {"data_align": data_align}
    sor2 = out / "SOR2"
    sor2.mkdir(parents=True, exist_ok=True)
    files: dict[str, bytes] = {}

    for name, spec in layout["players"].items():
        files[f"P_{name}.PAK"] = art_pack(
            us, spec, spak.KIND_PLAYER, player_art == "worst", **kw
        )
    for name, spec in layout["objects"].items():
        files[f"{name}.PAK"] = art_pack(us, spec, spak.KIND_OBJECT, False, **kw)
    for st in layout["stages"]:
        files[f"STG{st['stage']}.PAK"] = lz_pack(us, st["lz"], spak.KIND_STAGE, **kw)
    files["COMMON.PAK"] = lz_pack(us, layout["common_lz"], spak.KIND_COMMON, **kw)
    files["MENU.PAK"] = lz_pack(us, layout["menu_lz"], spak.KIND_MENU, **kw)
    if layout.get("ending_lz"):
        files["ENDING.PAK"] = lz_pack(us, layout["ending_lz"], spak.KIND_ENDING, **kw)
    ranges = core_ranges(layout)
    files["CORE_US.PAK"] = core_pack(us, ranges, ED_US, **kw)
    jp_info = None
    if jp_path is not None:
        jp = jp_path.read_bytes()
        jp_ranges, jp_info = map_ranges(us, jp, ranges)
        files["CORE_JP.PAK"] = core_pack(jp, jp_ranges, ED_JP, **kw)
    # SFX.PAK is keyed by request, not address: `sfx_rom` (the JP/EU
    # cartridge for its edition, booted as `sfx_region`) may stand in.
    sfx_path = sfx_rom or us_path
    plays = sfx_samples(
        sfx_path.read_bytes(), zram_after_boot(sfx_path, work, sfx_region)
    )
    sfx, sfx_info = sfx_pack(plays)
    if sfx is not None:
        files["SFX.PAK"] = sfx

    for name, extra in grow.items():  # test knob: the pack takes `extra` more bytes
        files[name] = files[name] + bytes(extra)

    for name, blob in files.items():
        (sor2 / name).write_bytes(blob)
    size = {n: len(b) for n, b in files.items()}
    load = {n: sectors(b) for n, b in size.items()}

    checks: list[dict[str, Any]] = []

    def check(what: str, used: int, limit: int, **more: Any) -> None:
        checks.append(
            {
                "check": what,
                "bytes": used,
                "limit": limit,
                "pass": used <= limit,
                **more,
            }
        )

    for name in layout["players"]:
        check(
            f"P_{name}.PAK in a player slot",
            load[f"P_{name}.PAK"],
            PLAYER_SLOT,
            spare=PLAYER_SLOT - load[f"P_{name}.PAK"],
        )
    check("MENU.PAK in the stage region", load["MENU.PAK"], STAGE_REGION)
    if "ENDING.PAK" in load:
        check(
            "ENDING.PAK in the stage region (after Stage 8's packs)",
            load["ENDING.PAK"],
            STAGE_REGION,
        )
    for st in layout["stages"]:
        base = load[f"STG{st['stage']}.PAK"] + load["COMMON.PAK"]
        secs = sorted(int(k) for k in st["sections"])
        for k in (2, 3):
            best, which = 0, []
            for i in range(max(1, len(secs) - k + 1)):
                window = secs[i : i + k]
                packs = sorted({p for s in window for p in st["sections"][str(s)]})
                used = sum(load[f"{p}.PAK"] for p in packs)
                if used > best:
                    best, which = used, packs
            if k == 2:
                check(
                    f"Stage {st['stage']} region (base, COMMON, two sections' objects)",
                    base + best,
                    STAGE_REGION,
                    objects=which,
                )
            else:
                checks.append(
                    {
                        "check": (
                            f"Stage {st['stage']} with three sections' objects"
                            " (reported)"
                        ),
                        "bytes": base + best,
                        "limit": STAGE_REGION,
                        "pass": None,
                        "objects": which,
                    }
                )
    for core in ("CORE_US.PAK", "CORE_JP.PAK"):
        if core in load:
            check(f"{core} in g_core_pak", load[core], CORE_ARRAY)
    check(
        "SFX bank in Sound RAM 0x08000-0x5FFFF", sfx_info["pcm_bytes"], sfx_pak.MAX_DATA
    )
    cache = sum(
        v
        for n, v in load.items()
        if n.startswith(("P_", "STG", "OBJ"))
        or n in ("COMMON.PAK", "MENU.PAK", "ENDING.PAK")
    )
    check(
        "4 MiB cartridge cache (players, stages, COMMON, MENU, ENDING, objects)",
        cache,
        CART_CACHE,
    )

    # What the stub SOR2.BIN loads (PAK_CHECK=1): each region as the game fills it.
    load_list: list[tuple[str, str, bool]] = []
    for name in layout["players"]:
        load_list.append(
            (f"P_{name}.PAK", "PAK_P2" if name in ("MAX", "SKATE") else "PAK_P1", True)
        )
    load_list.append(("MENU.PAK", "PAK_STAGE", True))
    for c in checks:
        if c["check"].startswith("Stage ") and "three sections" in c["check"]:
            n = int(c["check"].split()[1])
            load_list.append((f"STG{n}.PAK", "PAK_STAGE", True))
            load_list.append(("COMMON.PAK", "PAK_STAGE", False))
            load_list += [(f"{o}.PAK", "PAK_STAGE", False) for o in c["objects"]]
    if "ENDING.PAK" in files:
        load_list.append(("ENDING.PAK", "PAK_STAGE", True))
    load_list += [
        (n, "PAK_CORE", True) for n in ("CORE_US.PAK", "CORE_JP.PAK") if n in files
    ]

    return {
        "load_list": [
            {"file": f, "region": r, "first": first} for f, r, first in load_list
        ],
        "rom": {
            "path": str(us_path.relative_to(REPO))
            if us_path.is_relative_to(REPO)
            else str(us_path),
            "sha256": layout["rom_sha256"],
        },
        "jp_rom": None
        if jp_path is None
        else {
            "path": jp_path.name,
            "sha256": hashlib.sha256(jp_path.read_bytes()).hexdigest(),
            **(jp_info or {}),
        },
        "layout_sha256": hashlib.sha256(LAYOUT.read_bytes()).hexdigest()
        if LAYOUT.exists()
        else None,
        "options": {"data_align": data_align, "player_art": player_art, "grow": grow},
        "files": {
            n: {
                "bytes": size[n],
                "sectors_bytes": load[n],
                "sha256": hashlib.sha256(files[n]).hexdigest(),
            }
            for n in sorted(files)
        },
        "sfx": sfx_info,
        "checks": checks,
        "pass": all(c["pass"] is not False for c in checks),
    }


def find_roms(work: Path) -> tuple[Path | None, Path | None]:
    """The SoR2 cartridges rom_catalog finds in local/inputs/ (or $SOR_INPUTS,
    a folder in the repository), USA and JP/EU, None when absent (a .zip
    member is extracted to ``work``)."""
    import os
    import zipfile

    cat = rom_catalog.catalog(
        Path(os.environ.get("SOR_INPUTS", REPO / "local" / "inputs"))
    )
    found = {e["edition"]: e["source"] for e in cat["editions"] if e["present"]}

    def path(source: str) -> Path:
        if ".zip:" in source:
            archive, member = source.split(".zip:", 1)
            dest = work / Path(member).name
            with zipfile.ZipFile(REPO / f"{archive}.zip") as z:
                dest.write_bytes(z.read(member))
            return dest
        return REPO / source

    def present(edition: str) -> Path | None:
        return path(found[edition]) if edition in found else None

    return present("SOR2_USA"), present("SOR2_JP")


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("out", type=Path)
    ap.add_argument(
        "--rom", type=Path, help="SoR2 USA cartridge (default: rom_catalog)"
    )
    ap.add_argument(
        "--jp", type=Path, help="SoR2 JP/EU cartridge (default: rom_catalog)"
    )
    ap.add_argument("--no-jp", action="store_true")
    ap.add_argument(
        "--sfx-rom", type=Path, help="cartridge SFX.PAK comes from (default: --rom)"
    )
    ap.add_argument(
        "--sfx-region",
        help="run_sound region for --sfx-rom's boot (default: the BGM table's)",
    )
    ap.add_argument("--layout", type=Path, default=LAYOUT)
    ap.add_argument("--work", type=Path, default=REPO / "build" / "pack-sor2-work")
    ap.add_argument("--data-align", type=int, default=4)
    ap.add_argument("--player-art", choices=("exact", "worst"), default="exact")
    ap.add_argument("--grow", action="append", default=[], metavar="NAME=BYTES")
    args = ap.parse_args(argv)
    args.work.mkdir(parents=True, exist_ok=True)
    us, jp = (args.rom, args.jp) if args.rom else find_roms(args.work)
    if us is None:
        raise FileNotFoundError("SoR2 USA cartridge not in local/inputs/ (give --rom)")
    if args.no_jp:
        jp = None
    grow = {k: int(v) for k, v in (g.split("=") for g in args.grow)}
    report = build(
        args.out,
        us,
        jp,
        json.loads(args.layout.read_text()),
        args.work,
        args.data_align,
        args.player_art,
        grow,
        args.sfx_rom,
        args.sfx_region,
    )
    (args.out / "pack-report.json").write_text(json.dumps(report, indent=1) + "\n")
    inc = [
        (
            "/* Generated by tools/pack/pack_sor2.py: the stub SOR2.BIN pack"
            " check (M2.1b). */"
        ),
        "static const pak_check_t k_pak_check[] = {",
    ]
    inc += [
        f'    {{ "SOR2/{e["file"]}", {e["region"]}, {int(e["first"])} }},'
        for e in report["load_list"]
    ]
    (args.out / "pak_check.inc").write_text("\n".join([*inc, "};", ""]))
    for c in report["checks"]:
        mark = {True: "pass", False: "FAIL", None: "info"}[c["pass"]]
        print(
            f"{mark:4}  {c['bytes']:>9,} / {c['limit']:>9,}  {c['check']}"
            + (f"  {c['objects']}" if c.get("objects") else "")
        )
    print(
        f"SFX: {report['sfx']['effects']} effects, "
        f"{report['sfx']['unique_samples']} samples, "
        f"{report['sfx']['pcm_bytes']:,} B PCM"
        + (f"  ({report['sfx']['error']})" if "error" in report["sfx"] else "")
    )
    print("PACKS PASS" if report["pass"] else "PACKS FAIL", file=sys.stderr)
    return 0 if report["pass"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
