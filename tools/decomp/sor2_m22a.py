"""M2.2a gate checks for Streets of Rage 2 (USA) (master plan §8).

Run by ``tools/decomp/sor2_m22a.sh OUT_DIR`` after it has replayed the
routes on the lag-free reference and built the packs. Reads OUT_DIR and
writes ``OUT_DIR/m22a-report.json`` and the manifest
``OUT_DIR/sor2_manifest.json``. The gate:

1. routes valid: every replay ran without a fault or a lag-free giveup,
   and every whole-game route reached the ending (``$FFFC42`` = 16);
2. the static manifest (``callgraph.py``) holds every instruction the
   routes executed (``verify_coverage.py dynamic``); routine count recorded;
3. the M2.2c batch list (``batches.py``);
4. every route-time cartridge data read is in ``CORE_US.PAK``'s index;
5. the whole-game data-read set, packed (SPAK, ``tools/pack/spak.py``),
   fits ``g_core_pak`` (``SOR_GAME_CORE_PAK_SIZE``), and so does
   ``CORE_US.PAK``;
6. player 2 pressing Start to join and player 2 idle give different
   per-tick state in both references from the join tick on
   (``parity.py p2-join``), and the check rejects the pre-M2.2a readers
   (``--strip-p2``).

Also reported (not M2.2a gate clauses): M2.1b's pack coverage on these
routes (every art DMA in a player or object pack, every LZ stream in a
stage, ``COMMON``, ``MENU`` or ``ENDING`` pack, every banked DAC sample in
``SFX.PAK``), the stage region and object sections against the committed
layout (M2.1a's open question on two-player routes), and the ticks where
the logic overran its frame (``lag_free_catchups``).

    ./invenv.sh python -m tools.decomp.sor2_m22a ROM OUT_DIR [--command TEXT]
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections.abc import Sequence
from pathlib import Path
from typing import Any

from tools.decomp import batches as batches_mod
from tools.decomp import callgraph, parity
from tools.decomp.verify_coverage import instruction_starts, read_cover
from tools.pack import pack_sor2, sor2_census, sor2_layout, spak

REPO = Path(__file__).resolve().parents[2]
WHOLE_GAME = ("1p-brawl", "1p-air", "1p-grapple", "2p-ab-brawl", "2p-ms-air")
ROUTES = (
    *WHOLE_GAME,
    "char0",
    "char1",
    "char2",
    "char3",
    "duel",
    "continue-gameover",
    "options",
)
ENDING_STAGE = 16


def core_array_bytes() -> int:
    return pack_sor2.core_array_bytes()


def summary_line(path: Path) -> dict[str, str]:
    text = path.read_text()
    return dict(re.findall(r"(\w+)=([0-9A-Fx]+)", text))


def check_routes(out: Path, routes: Sequence[str]) -> tuple[bool, dict[str, Any]]:
    info: dict[str, Any] = {}
    ok = True
    for name in routes:
        s = summary_line(out / f"{name}.out")
        m = re.search(r"(\d+) frames", (out / f"{name}.out").read_text())
        assert m is not None
        frames = int(m.group(1))
        ctx = batches_mod.read_ctx(out / f"{name}.ctx")
        last_stage = max(st for _, st, _ in ctx.values())
        r: dict[str, Any] = {
            "ticks": frames,
            "faulted": int(s.get("faulted", "1")),
            "lag_free_giveups": int(s.get("lag_free_giveups", "-1")),
            "lag_free_catchups": int(s.get("lag_free_catchups", "-1")),
            "highest_stage_word": last_stage,
        }
        r["pass"] = (
            r["faulted"] == 0
            and r["lag_free_giveups"] == 0
            and (name not in WHOLE_GAME or last_stage >= ENDING_STAGE)
        )
        ok = ok and bool(r["pass"])
        info[name] = r
    return ok, info


def packed_size(rom: bytes, ranges: list[tuple[int, int]]) -> int:
    entries = [spak.Entry(a, n, rom[a : a + n]) for a, n in ranges]
    blob = spak.build(spak.KIND_CORE, 0, entries)
    return len(blob)


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("rom", type=Path)
    ap.add_argument("out", type=Path)
    ap.add_argument("--command", default="")
    ap.add_argument(
        "--routes", default=",".join(ROUTES), help="comma-separated (development runs)"
    )
    args = ap.parse_args(argv)
    routes = [r for r in args.routes.split(",") if r]
    rom = args.rom.read_bytes()
    out = args.out
    report: dict[str, Any] = {
        "command": args.command,
        "rom_sha256": __import__("hashlib").sha256(rom).hexdigest(),
    }
    gate: dict[str, bool] = {}

    # 1. Routes.
    gate["routes"], report["routes"] = check_routes(out, routes)
    gate["routes"] &= set(routes) == set(ROUTES)

    # 2. Manifest and dynamic cross-check.
    g = callgraph.Graph(rom, "sor2")
    g.build()
    manifest = g.manifest()
    (out / "sor2_manifest.json").write_text(json.dumps(manifest, indent=1) + "\n")
    starts = instruction_starts(manifest)
    pcs = read_cover([out / f"{n}.first" for n in routes])
    missing = sorted(pc for pc in pcs if pc not in starts)
    ran = {
        r["start"] for r in manifest["routines"] if int(r["start"], 16) in pcs
    }  # entry ran
    report["manifest"] = {
        k: manifest[k]
        for k in (
            "routine_count",
            "instruction_count",
            "code_bytes",
            "by_how",
            "dynamic_sites",
            "address_constants_not_code",
        )
    }
    report["manifest"]["tables"] = len(manifest["tables"])
    report["dynamic"] = {
        "executed_instructions": len(pcs),
        "missing": len(missing),
        "missing_first": [f"{pc:06X}" for pc in missing[:20]],
        "routines_ran": len(ran),
    }
    gate["manifest_covers_executed"] = not missing

    # 3. Batches.
    b = batches_mod.batches(manifest, out)
    report["batches"] = [
        {k: v for k, v in x.items() if k != "starts"} for x in b["batches"]
    ]
    (out / "batches.json").write_text(json.dumps(b, indent=1) + "\n")
    (out / "batches.md").write_text(batches_mod.markdown(b))

    # 4-5. Data reads and packs.
    runs = [sor2_census.load_run(out / n, len(rom)) for n in routes]
    detail: dict[str, Any] = {}
    census = sor2_census.census(rom, runs, detail=detail)
    data = detail["route_data"] - detail["route_sound"]
    sor2 = out / "packs" / "SOR2"
    core = spak.parse((sor2 / "CORE_US.PAK").read_bytes())
    core_set = sor2_census.ByteSet.from_ranges(
        len(rom), [(a, n) for a, n, _, _ in core.index]
    )
    data_missing = data - core_set
    data_ranges = sor2_layout.merge(data.ranges())
    array = core_array_bytes()
    set_packed = packed_size(rom, data_ranges)
    core_bytes = (sor2 / "CORE_US.PAK").stat().st_size
    report["data_reads"] = {
        "route_data_bytes": data.count(),
        "missing_from_core_us": data_missing.count(),
        "missing_ranges": [f"{a:06X}+{n}" for a, n in data_missing.ranges()[:10]],
        "set_ranges": len(data_ranges),
        "set_packed_bytes": set_packed,
        "set_packed_sectors_bytes": -(-set_packed // 2048) * 2048,
        "core_us_pak_bytes": core_bytes,
        "core_us_pak_sectors_bytes": -(-core_bytes // 2048) * 2048,
        "g_core_pak_bytes": array,
        "m2_1a_route_data_bytes": 106097,
    }
    gate["data_reads_in_core_us"] = data_missing.count() == 0
    gate["data_set_fits_g_core_pak"] = (
        -(-set_packed // 2048) * 2048 <= array
        and -(-core_bytes // 2048) * 2048 <= array
    )

    report_files = json.loads((out / "packs" / "pack-report.json").read_text())["files"]
    art: list[tuple[int, int]] = []
    lz_all: set[int] = set()
    for name in report_files:
        if name.startswith(("P_", "OBJ")):
            art += [
                (a, size)
                for a, _, _, size in spak.parse((sor2 / name).read_bytes()).index
            ]
        if name.startswith(("STG", "COMMON", "MENU", "ENDING")):
            lz_all |= {a for a, *_ in spak.parse((sor2 / name).read_bytes()).index}
    art.sort()
    zram = pack_sor2.zram_after_boot(args.rom, out / "pack-work")
    sfx_sources = {p.rom for p in pack_sor2.sfx_samples(rom, zram) if p.rom is not None}
    dma_missing, lz_missing, dac_missing = set(), set(), set()
    for run in runs:
        for e in run.events:
            if e.kind == "dma" and e.fields[3] in (
                sor2_census.PLAYER_ART_VRAM,
                sor2_census.OBJECT_ART_VRAM,
            ):
                src, n = e.fields[0], e.fields[1]
                if not any(a <= src and src + n <= a + size for a, size in art):
                    dma_missing.add(src)
            elif e.kind == "lz" and e.fields[0] not in lz_all:
                lz_missing.add(e.fields[0])
            elif e.kind == "dac" and e.fields[0] not in sfx_sources:
                dac_missing.add(e.fields[0])
    report["pack_coverage"] = {
        "art_dma_missing": sorted(f"{a:06X}" for a in dma_missing),
        "lz_missing": sorted(f"{a:06X}" for a in lz_missing),
        "dac_missing": sorted(f"{a:06X}" for a in dac_missing),
    }
    report["pack_coverage"]["pass"] = not (dma_missing or lz_missing or dac_missing)

    # Two-player object sections against the committed layout (reported).
    layout = json.loads(pack_sor2.LAYOUT.read_text())
    obj_name = {int(v["first"], 16): k for k, v in layout["objects"].items()}
    new_sections = []
    for st in census["stages"]:
        committed: dict[str, list[str]] = next(
            (x["sections"] for x in layout["stages"] if x["stage"] == st["stage"]), {}
        )
        for sec, firsts in st["object_sections"].items():
            names = sorted(obj_name.get(int(f, 16), f) for f in firsts)
            if not set(names) <= set(committed.get(sec, [])):
                new_sections.append(
                    {
                        "stage": st["stage"],
                        "section": int(sec),
                        "objects": names,
                        "layout": committed.get(sec, []),
                    }
                )
    report["stage_region"] = {
        "region_bytes": census["verdict"]["stage_region_bytes"],
        "region_three_sections_bytes": census["verdict"][
            "stage_region_three_sections_bytes"
        ],
        "stage_budget_bytes": sor2_census.STAGE_BUDGET,
        "sections_not_in_layout": new_sections,
        "census_core_verdict": census["verdict"]["core"],
    }

    # 6. Player 2 join parity in both references, and the failure case.
    work = out / "parity"
    parity.build(work)
    join = parity.p2_join(work, args.rom, strip=False)
    stripped = parity.p2_join(work, args.rom, strip=True)
    report["p2_join"] = join
    report["p2_join_failure_case"] = stripped
    gate["p2_join_differs_both_references"] = join["pass"]
    gate["p2_join_rejects_pre_m22a_readers"] = not stripped["pass"]

    report["gate"] = gate
    report["gate_pass"] = all(gate.values())
    (out / "m22a-report.json").write_text(json.dumps(report, indent=1) + "\n")
    for k, v in gate.items():
        print(f"{'PASS' if v else 'FAIL'}  {k}")
    pc = report["pack_coverage"]
    print(
        f"{'pass' if pc['pass'] else 'FAIL'}  (reported, M2.1b) pack coverage: "
        f"art DMAs missing {pc['art_dma_missing']}, LZ streams missing "
        f"{len(pc['lz_missing'])}, DAC missing {pc['dac_missing']}"
    )
    print(
        f"{manifest['routine_count']} routines, {len(ran)} ran; "
        f"{len(pcs):,} executed instructions, {len(missing)} missing; "
        f"data reads {data.count():,} B, packed {set_packed:,} B of {array:,}"
    )
    print("M2.2a GATE " + ("PASS" if report["gate_pass"] else "FAIL"))
    return 0 if report["gate_pass"] else 1


if __name__ == "__main__":
    sys.exit(main())
