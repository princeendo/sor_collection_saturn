"""Host checks of the Streets of Rage 2 packs (M2.1b gate, Host tier).

1. LZ: every stream in the layout, unpacked by ``sor2_lz.py``, equals what
   the game's own 68000 routine ($0030C0) writes on the host 68000 core
   (``tools/host_ref/mdrt/lz_ref.c``), byte for byte, packed length too.
2. DAC: every sample request's writes from ``sor2_dac.py`` equal the C DAC
   model's (``tools/host_ref/mdrt/dac_ref.c``), values and times.
3. Packs: every SPAK entry holds exactly the cartridge bytes (raw) or the
   unpacked stream (LZ) at its address; ``SFX.PAK``, when built, holds each
   request's PCM.
4. Route coverage (with the census runs): every cartridge byte the routes
   read as data (not code, graphics or sound) is in ``CORE_US.PAK``'s
   index, every art block they DMA is in a player or object pack, every LZ
   stream they unpack is in a stage, ``COMMON``, ``MENU`` or ``ENDING`` pack, and every
   banked DAC sample they play is in ``SFX.PAK``'s requests.

    ./invenv.sh python -m tools.pack.verify_sor2_packs PACK_OUT [--census DIR]
"""

from __future__ import annotations

import argparse
import json
import subprocess
import sys
from collections.abc import Sequence
from pathlib import Path
from typing import Any

from tools.pack import pack_sor2, sor2_census, sor2_dac, sor2_layout, sor2_lz, spak

REPO = Path(__file__).resolve().parents[2]
MDRT = REPO / "tools" / "host_ref" / "mdrt"


def build_tool(work: Path, name: str, sources: Sequence[str]) -> Path:
    out = work / name
    subprocess.run(
        [
            "clang",
            "-std=c11",
            "-O2",
            f"-I{MDRT}",
            *(str(MDRT / s) for s in sources),
            "-o",
            str(out),
        ],
        check=True,
    )
    return out


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("packs", type=Path, help="pack_sor2.py's OUT_DIR")
    ap.add_argument(
        "--census", type=Path, help="sor2_census.sh output (route coverage)"
    )
    ap.add_argument("--work", type=Path, default=REPO / "build" / "verify-sor2-work")
    args = ap.parse_args(argv)
    args.work.mkdir(parents=True, exist_ok=True)
    report = json.loads((args.packs / "pack-report.json").read_text())
    layout = json.loads(pack_sor2.LAYOUT.read_text())
    rom_path = REPO / report["rom"]["path"]
    rom = rom_path.read_bytes()
    results: list[tuple[str, bool, str]] = []

    # 1. LZ against the 68000 routine.
    lz_ref = build_tool(args.work, "lz_ref", ["lz_ref.c", "m68k.c"])
    streams = sorted(
        {(int(s, 16), int(d, 16)) for st in layout["stages"] for s, d in st["lz"]}
        | {
            (int(s, 16), int(d, 16))
            for s, d in layout["common_lz"]
            + layout["menu_lz"]
            + layout.get("ending_lz", [])
        }
    )
    out = subprocess.run(
        [str(lz_ref), str(rom_path)],
        input="".join(f"{s:X} {d:X}\n" for s, d in streams),
        capture_output=True,
        text=True,
        check=True,
    ).stdout.split("\n")
    bad = []
    unpacked = {}
    for line in filter(None, out):
        src_hex, packed, length_text, data_hex = line.split()
        a = int(src_hex, 16)
        mine, mine_packed = sor2_lz.unpack(rom, a)
        unpacked[a] = (mine, mine_packed)
        if (
            mine != bytes.fromhex(data_hex)
            or mine_packed != int(packed)
            or len(mine) != int(length_text)
        ):
            bad.append(src_hex)
    results.append(
        (
            "LZ: every layout stream equals the 68000 routine's output",
            not bad and len(unpacked) == len(streams),
            f"{len(unpacked) - len(bad)} / {len(streams)} streams, "
            f"{sum(len(m) for m, _ in unpacked.values()):,} B"
            + (f"; differ {bad[:5]}" if bad else ""),
        )
    )

    # 2. DAC against the C model.
    zram = pack_sor2.zram_after_boot(rom_path, args.work)
    plays = pack_sor2.sfx_samples(rom, zram)
    dac_ref = build_tool(args.work, "dac_ref", ["dac_ref.c", "md_dac.c"])
    (args.work / "zram.bin").write_bytes(zram)
    lines = subprocess.run(
        [str(dac_ref), str(rom_path), str(args.work / "zram.bin")],
        input="".join(f"{p.request:02X}\n" for p in plays),
        capture_output=True,
        text=True,
        check=True,
    ).stdout.split("\n")
    i, differ, writes = 0, [], 0
    for p in plays:
        _, count_text = lines[i].split()
        n = int(count_text)
        ref = [
            (int(v, 16), int(t))
            for v, t in (lines[i + 1 + k].split() for k in range(n))
        ]
        i += 1 + n
        writes += n
        if sor2_dac.writes(p) != ref:
            differ.append(f"${p.request:02X}")
    results.append(
        (
            "DAC: every request's writes equal the C model's (values and times)",
            not differ,
            f"{len(plays) - len(differ)} / {len(plays)} requests, {writes:,} writes"
            + (f"; differ {differ}" if differ else ""),
        )
    )

    # 3. Pack contents.
    sor2 = args.packs / "SOR2"
    wrong, entries = [], 0
    for name in sorted(report["files"]):
        if name == "SFX.PAK" or name == "CORE_JP.PAK":
            continue
        pak = spak.parse((sor2 / name).read_bytes())
        for a, rom_bytes, off, size in pak.index:
            entries += 1
            data = pak.data[off : off + size]
            if (
                a in unpacked
                and unpacked[a][1] == rom_bytes
                and pak.kind
                in (spak.KIND_STAGE, spak.KIND_COMMON, spak.KIND_MENU, spak.KIND_ENDING)
            ):
                ok = data == unpacked[a][0]
            else:
                ok = rom_bytes == size and data == rom[a : a + size]
            if not ok:
                wrong.append(f"{name} ${a:06X}")
    results.append(
        (
            "packs: every entry holds the cartridge bytes or the unpacked stream"
            " at its address",
            not wrong,
            f"{entries:,} entries" + (f"; wrong {wrong[:5]}" if wrong else ""),
        )
    )
    if (sor2 / "SFX.PAK").exists():
        from tools.pack import sfx_pak

        blob = (sor2 / "SFX.PAK").read_bytes()
        head, ents = sfx_pak.parse(blob)
        data = blob[head["data_offset"] : head["data_offset"] + head["data_bytes"]]
        ok = len(ents) == len(plays) and all(
            data[e["offset"] : e["offset"] + e["samples"]]
            == bytes((v - 128) & 0xFF for v, _ in sor2_dac.writes(p))
            for e, p in zip(ents, plays, strict=True)
        )
        results.append(
            (
                "SFX.PAK: each request's PCM is its decoded writes",
                ok,
                f"{len(ents)} effects",
            )
        )
    else:
        results.append(("SFX.PAK built", False, report["sfx"].get("error", "missing")))

    # 4. Route coverage.
    if args.census is not None:
        runs = sor2_layout.load_runs(rom, args.census)
        detail: dict[str, Any] = {}
        sor2_census.census(rom, runs, detail=detail)
        core = spak.parse((sor2 / "CORE_US.PAK").read_bytes())
        core_set = sor2_census.ByteSet.from_ranges(
            len(rom), [(a, n) for a, n, _, _ in core.index]
        )
        missing = detail["route_data"] - detail["route_sound"] - core_set
        results.append(
            (
                "coverage: every route-time data read is in CORE_US.PAK's index",
                missing.count() == 0,
                f"{(detail['route_data'] - detail['route_sound']).count():,} B read; "
                f"missing {missing.count()} B"
                + (
                    f" from {[f'${a:06X}+{n}' for a, n in missing.ranges()[:5]]}"
                    if missing.count()
                    else ""
                ),
            )
        )
        art = {}
        for name in report["files"]:
            if name.startswith(("P_", "OBJ")):
                for a, _, _, size in spak.parse((sor2 / name).read_bytes()).index:
                    art[a] = size
        art_ranges = sorted(art.items())
        lz_all = set()
        for name in report["files"]:
            if name.startswith(("STG", "COMMON", "MENU", "ENDING")):
                lz_all |= {a for a, *_ in spak.parse((sor2 / name).read_bytes()).index}
        dma_missing, lz_missing, dac_missing = set(), set(), set()
        sfx_sources = {p.rom for p in plays if p.rom is not None}
        for run in runs:
            for e in run.events:
                if e.kind == "dma" and e.fields[3] in (
                    sor2_census.PLAYER_ART_VRAM,
                    sor2_census.OBJECT_ART_VRAM,
                ):
                    src, n = e.fields[0], e.fields[1]
                    if not any(
                        a <= src and src + n <= a + size for a, size in art_ranges
                    ):
                        dma_missing.add(src)
                elif e.kind == "lz" and e.fields[0] not in lz_all:
                    lz_missing.add(e.fields[0])
                elif e.kind == "dac" and e.fields[0] not in sfx_sources:
                    dac_missing.add(e.fields[0])
        frames = cells = tiles = shared = excess = 0
        for name in sor2_layout.RUNS:
            for line in (args.census / f"{name}.events").open():
                if line.startswith("sat2-total"):
                    p_ = line.split()
                    frames, cells, tiles, shared = (
                        frames + int(p_[1]),
                        cells + int(p_[3]),
                        tiles + int(p_[5]),
                        shared + int(p_[7]),
                    )
                elif line.startswith("sat2 "):
                    p_ = line.split()
                    excess = max(excess, int(p_[3]) - int(p_[4]))
        results.append(
            (
                "object window ($AA00) tile sharing within a frame"
                " (reported, M2.1a open question)",
                True,
                f"{shared:,} of {frames:,} frames; {cells:,} cells, "
                f"{tiles:,} distinct tiles; "
                f"most in one frame {excess} cells ({excess * 32:,} B)",
            )
        )
        results += [
            (
                "coverage: every art block the routes DMA is in a player"
                " or object pack",
                not dma_missing,
                f"missing {sorted(f'${a:06X}' for a in dma_missing)[:5]}"
                if dma_missing
                else "",
            ),
            (
                "coverage: every LZ stream the routes unpack is in a stage,"
                " COMMON, MENU or ENDING pack",
                not lz_missing,
                f"missing {sorted(f'${a:06X}' for a in lz_missing)[:5]}"
                if lz_missing
                else "",
            ),
            (
                "coverage: every banked DAC sample the routes play is an"
                " SFX.PAK request",
                not dac_missing,
                f"missing {sorted(f'${a:06X}' for a in dac_missing)[:5]}"
                if dac_missing
                else "",
            ),
        ]

    ok = True
    lines_out = []
    for name, passed, detail_s in results:
        ok &= passed
        lines_out.append(
            f"{'PASS' if passed else 'FAIL'}  {name}"
            f"{'  (' + detail_s + ')' if detail_s else ''}"
        )
    lines_out.append("VERIFY " + ("PASS" if ok else "FAIL"))
    (args.packs / "verify.txt").write_text("\n".join(lines_out) + "\n")
    print("\n".join(lines_out))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
