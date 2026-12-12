"""Group a manifest's routines into lifting batches for M2.2c (M2.2a).

Each routine goes to the batch of the earliest point in the game where its
entry ran on any route (``run_mdrt --pc-first``, with ``--frame-extra`` logging
the game mode word ``$FFFC02`` and the stage and section words ``$FFFC42``
and ``$FFFC44`` each tick). Order of the game: boot and attract, menus,
Stage 1 ... Stage 8, ending. Then:

- the 68000 sound driver (``$040000`` and up) is its own batch;
- routines that ran only on two-player routes go to "two-player only",
  only on the Duel route to "duel", only on the continue route to
  "continue, game over and attract";
- routines no route ran are "static only", by how ``callgraph.py`` found
  them (triage: some may be data that decodes as code).

    ./invenv.sh python -m tools.decomp.batches MANIFEST RUN_DIR \
        [--json OUT] [--markdown OUT]

RUN_DIR holds ``<route>.first`` and ``<route>.ctx`` per route; route names
starting ``2p-`` are two-player, ``duel`` the Duel route,
``continue-gameover`` the continue route. A batch's instruction count
holds each instruction once: an instruction that several routines share
counts in the first batch, in list order, that holds one of them.
"""

from __future__ import annotations

import argparse
import json
import sys
from collections import Counter, defaultdict
from collections.abc import Mapping, Sequence
from pathlib import Path
from typing import Any

SOUND_BASE = 0x040000
IN_GAME = 0x14
MODE_NAMES = {
    0x00: "reset",
    0x04: "title",
    0x0C: "menu",
    0x18: "select",
    0x14: "game",
    0x24: "logo",
    0x28: "game over",
}


def routine_insns(r: Mapping[str, Any]) -> set[int]:
    out: set[int] = set()
    for a, _, lens in r["ranges"]:
        pc = int(a, 16)
        for d in lens:
            out.add(pc)
            pc += 2 * int(d)
    return out


def read_ctx(path: Path) -> dict[int, tuple[int, int, int]]:
    """tick -> (mode, stage, section) from a --frame-extra log of
    FC02,FC03,FC42,FC43,FC44,FC45."""
    out: dict[int, tuple[int, int, int]] = {}
    for line in path.read_text().splitlines():
        f = line.split()
        b = [int(x, 16) for x in f[-6:]]
        out[int(f[0])] = (b[1] & 0x7C, (b[2] << 8) | b[3], (b[4] << 8) | b[5])
    return out


def place(mode: int, stage: int) -> tuple[int, str]:
    """(order in the game, batch name) of a tick's context."""
    if mode == IN_GAME:
        if stage >= 16:
            return 100, "ending"
        n = stage // 2 + 1
        return 10 + n, f"stage {n}"
    if mode in (0x0C, 0x18):
        return 5, "menus and select"
    return 1, "boot, logos, title and attract"


def batches(manifest: dict[str, Any], run_dir: Path) -> dict[str, Any]:
    how = {r["start"]: r["how"] for r in manifest["routines"]}
    insns = {r["start"]: routine_insns(r) for r in manifest["routines"]}
    entries = {int(r["start"], 16): r["start"] for r in manifest["routines"]}
    # routine -> list of (order, name, route) where its entry first ran
    seen: dict[str, list[tuple[int, str, str]]] = defaultdict(list)
    for first in sorted(run_dir.glob("*.first")):
        route = first.stem
        if not (run_dir / f"{route}.ctx").exists():
            continue
        ctx = read_ctx(run_dir / f"{route}.ctx")
        for line in first.read_text().splitlines():
            pc_s, tick_s = line.split()
            r = entries.get(int(pc_s, 16))
            if r is None:
                continue
            mode, stage, _ = ctx.get(int(tick_s), (0, 0, 0))
            order, name = place(mode, stage)
            seen[r].append((order, name, route))
    ran_1p = {
        r
        for r, v in seen.items()
        if any(
            not x[2].startswith("2p-") and x[2] not in ("duel", "continue-gameover")
            for x in v
        )
    }
    groups: dict[str, list[str]] = defaultdict(list)
    for r in how:
        start = int(r, 16)
        if start >= SOUND_BASE:
            groups["sound driver (68000)"].append(r)
        elif r not in seen:
            groups[f"static only ({how[r]})"].append(r)
        else:
            routes = {x[2] for x in seen[r]}
            if r in ran_1p:
                order, name, _ = min(
                    x
                    for x in seen[r]
                    if not x[2].startswith("2p-")
                    and x[2] not in ("duel", "continue-gameover")
                )
                groups[name].append(r)
            elif any(x.startswith("2p-") for x in routes):
                groups["two-player only"].append(r)
            elif "duel" in routes:
                groups["duel"].append(r)
            else:
                groups["continue, game over and attract"].append(r)
    batch_order = [
        "boot, logos, title and attract",
        "menus and select",
        *[f"stage {n}" for n in range(1, 9)],
        "ending",
        "two-player only",
        "duel",
        "continue, game over and attract",
        "sound driver (68000)",
    ]
    names = batch_order + sorted(g for g in groups if g not in batch_order)
    out = []
    counted: set[int] = set()
    for i, name in enumerate(n for n in names if groups.get(n)):
        rs = sorted(groups[name])
        own = set().union(*(insns[r] for r in rs)) - counted
        counted |= own
        out.append(
            {
                "batch": i + 1,
                "name": name,
                "routines": len(rs),
                "instructions": len(own),
                "how": dict(Counter(how[r] for r in rs)),
                "starts": rs,
            }
        )
    return {"routines": len(how), "batches": out}


def markdown(result: dict[str, Any]) -> str:
    lines = [
        "| Batch | Routines | Instructions | Found by |",
        "| --- | ---: | ---: | --- |",
    ]
    for b in result["batches"]:
        found = ", ".join(f"{k} {v}" for k, v in sorted(b["how"].items()))
        lines.append(
            f"| {b['batch']}. {b['name']} | {b['routines']} "
            f"| {b['instructions']:,} | {found} |"
        )
    return "\n".join(lines) + "\n"


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("manifest", type=Path)
    ap.add_argument("run_dir", type=Path)
    ap.add_argument("--json", type=Path)
    ap.add_argument("--markdown", type=Path)
    args = ap.parse_args(argv)
    result = batches(json.loads(args.manifest.read_text()), args.run_dir)
    if args.json:
        args.json.write_text(json.dumps(result, indent=1) + "\n")
    md = markdown(result)
    if args.markdown:
        args.markdown.write_text(md)
    print(md, end="")
    return 0


if __name__ == "__main__":
    sys.exit(main())
