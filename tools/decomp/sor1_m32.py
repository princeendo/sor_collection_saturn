"""M3.2 lift queue for Streets of Rage (World).

    ./invenv.sh python -m tools.decomp.sor1_m32 RUN_DIR OUT.tsv

RUN_DIR is ``tools/decomp/sor1_m32.sh``'s output. The queue holds every entry
of the manifest that has to be C: all but the triage's classes a, b and s
(``research/m3.2a-never-ran-triage.tsv``), the sound driver, the points inside
other code (``sor2_m22b.inner_entries``) and what is lifted already. Callees and
the owners of shared code come first, as in *SoR2*'s queue
(``sor2_m22c.order_queue``); among those ready at once, the first two-player game's
order counts, so Stage 1 is complete before Stage 2 begins.

Rows are cut into waves and, in each, batches of about ``BATCH`` instructions, one
worker and one source file each: the batches of a wave need nothing of each other.
``cold``: no route ran the entry while a stage loads or plays (menus, endings);
``?``: no route ran it at all.
"""

from __future__ import annotations

import argparse
import json
import re
from collections.abc import Callable, Mapping, Sequence
from pathlib import Path
from typing import Any

from tools.decomp.batches import read_ctx, routine_insns
from tools.decomp.sor2_m22b import (
    call_edges,
    dispatch_targets,
    inner_entries,
    owners,
    read_first,
    read_targets,
)
from tools.decomp.sor2_m22c import order_queue, tail_edges
from tools.decomp.verify_coverage import read_triage
from tools.pack.sor2_census import FETCH

REPO = Path(__file__).resolve().parents[2]
TRIAGE = REPO / "research" / "m3.2a-never-ran-triage.tsv"
SOURCE = REPO / "src" / "sor1" / "game"
SOUND_BASE = 0x072000
BATCH = 300
IN_GAME = 0x16
OVERRUN = {0x003244}  # table $002D00 read past its end: inside an instruction
ROUTES = (  # the queue's order: the first route that runs an entry places it
    "2p-good-ending",
    "2p-blaze",
    "2p-blaze-partner",
    "1p-axel",
    "1p-blaze",
    "1p-adam",
    "1p-adam-accept",
    "2p-bad-ending",
    "options",
    "attract",
    "continue",
    "game-over",
    "2p-continue",
    "2p-game-over",
    "join",
    "jp-2p-good-ending",
    "jp-2p-bad-ending",
    "jp-1p-axel",
    "jp-attract",
)


def lifted(source: Path = SOURCE) -> set[int]:
    tag = re.compile(r"@(?:routine|inside) \$([0-9A-Fa-f]{6})")
    return {int(x, 16) for f in source.glob("*.c") for x in tag.findall(f.read_text())}


def first_runs(run_dir: Path) -> dict[int, tuple[int, str, int, str]]:
    out: dict[int, tuple[int, str, int, str]] = {}
    for rank, route in enumerate(ROUTES):
        ctx = read_ctx(run_dir / f"{route}.ctx")
        for pc, tick in read_first(run_dir / f"{route}.first").items():
            if pc not in out:
                mode, stage, _ = ctx.get(tick, (0, 0, 0))
                place = f"stage {stage + 1}" if mode == IN_GAME & 0x7C else "menus"
                out[pc] = (rank, route, tick, place)
    return out


def warm(run_dir: Path, rom_size: int = 0x80000) -> bytearray:
    """1 for each cartridge byte some route ran while a stage loads or plays
    (contexts 1-8 of ``run_mdrt --rom-map``)."""
    out = 0
    for route in ROUTES:
        planes = (run_dir / f"{route}.map").read_bytes()
        for ctx in range(1, 9):
            out |= int.from_bytes(planes[ctx * rom_size : (ctx + 1) * rom_size], "big")
    return bytearray(b & FETCH for b in out.to_bytes(rom_size, "big"))


def batches(
    rows: Sequence[dict[str, Any]],
    needs: Mapping[int, set[int]],
    size: Mapping[int, int],
    limit: int = BATCH,
    place: Callable[[int], int] = lambda _: 0,
) -> list[dict[str, Any]]:
    """The rows (callees first) in waves, cut into batches of about `limit`
    instructions. A wave holds the entries whose callees are all in earlier waves,
    or in the same batch, so its batches can be lifted at the same time. Each row
    gets ``wave`` and ``batch``. Entries that call each other share a batch. Within a
    wave they go by ``place`` first, then in the order of `rows`."""
    at = {r["entry"]: i for i, r in enumerate(rows)}
    groups: list[list[dict[str, Any]]] = []
    home: dict[int, int] = {}
    for r in rows:
        # A group's rows follow each other; one needs a later one of its group.
        last = groups[-1] if groups else []
        if any(
            at.get(e, -1) >= at[r["entry"]] for m in last for e in needs[m["entry"]]
        ):
            last.append(r)
        else:
            groups.append([r])
        home[r["entry"]] = len(groups) - 1
    level: list[int] = []
    for g, group in enumerate(groups):
        below = {home[e] for r in group for e in needs[r["entry"]] if e in home} - {g}
        level.append(1 + max((level[b] for b in below), default=0))

    out: list[dict[str, Any]] = []
    number = wave = filled = 0
    done = 0  # the levels up to here are in earlier waves
    weight = [sum(size[r["entry"]] for r in g) for g in groups]
    top = max(level, default=0)
    while done < top:
        # Levels too small for a batch of their own share one, in order.
        end = done + 1
        total = sum(w for w, n in zip(weight, level, strict=True) if n == end)
        while end < top:
            more = sum(w for w, n in zip(weight, level, strict=True) if n == end + 1)
            if total + more > limit:
                break
            total, end = total + more, end + 1
        wave, number, filled = wave + 1, number + 1, 0
        for _, _, g in sorted(
            (n, place(groups[g][0]["entry"]), g)
            for g, n in enumerate(level)
            if done < n <= end
        ):
            if filled and filled + weight[g] > limit and end == done + 1:
                number, filled = number + 1, 0
            filled += weight[g]
            for r in groups[g]:
                out.append({**r, "wave": wave, "batch": number})
        done = end
    return out


def reached(manifest: Mapping[str, Any], within: set[int]) -> set[int]:
    """The entries that the code of ``within`` runs into, calls or has in a table."""
    own = owners(manifest["routines"])
    out = {e for e, by in own.items() if by & within}
    for r in manifest["routines"]:
        if any(own.get(int(c, 16), set()) & within for c in r["callers"]):
            out.add(int(r["start"], 16))
    for t in manifest["tables"]:
        if any(own.get(int(s, 16), set()) & within for s in t["sites"]):
            out |= {int(e, 16) for e in t["entries"]}
    return out - OVERRUN


def check(
    manifest: Mapping[str, Any], pairs: Sequence[tuple[int, int]], reached: set[int]
) -> None:
    """Stop on a dropped entry that code to lift needs (``reached``), and on a
    table's jump that a route took to an entry no table holds: one was cut short."""
    if reached:
        raise SystemExit(
            "dropped but reached: " + " ".join(f"${e:06X}" for e in reached)
        )
    routines = manifest["routines"]
    held = {int(e, 16) for t in manifest["tables"] for e in t["entries"]}
    # "passed": the site is a plain jump to a dispatcher that reads the table.
    read = [t for t in manifest["tables"] if t["kind"] != "passed"]
    sites = {int(s, 16) for t in read for s in t["sites"]}
    # An interrupt can come at a site.
    held |= {int(r["start"], 16) for r in routines if r["how"] == "vector"}
    own = owners(routines)
    if cut := {
        f"${s:06X}->${t:06X}"
        for t, s in pairs
        if s in sites and t not in held and not own[s] & own.get(t, set())
    }:
        raise SystemExit("in no table: " + " ".join(sorted(cut)))


def queue(
    run_dir: Path, triage: Path = TRIAGE
) -> tuple[list[dict[str, Any]], dict[str, int]]:
    manifest = json.loads((run_dir / "sor1_manifest.json").read_text())
    routines = manifest["routines"]
    runs = first_runs(run_dir)
    pairs = [p for r in ROUTES for p in read_targets(run_dir / f"{r}.targets")]
    inner = inner_entries(routines, dispatch_targets(routines, pairs))
    classes = read_triage(triage)
    game = {e for r in routines if (e := int(r["start"], 16)) < SOUND_BASE}
    dropped = {e for e in game if e not in runs and classes.get(e) in ("a", "b")}
    unknown = {e for e in game if e not in runs and e not in classes}
    if unknown:
        raise SystemExit("not triaged: " + " ".join(f"${e:06X}" for e in unknown))
    within = game - inner - dropped
    for e in within - runs.keys():  # class e: after everything a route runs
        runs[e] = (len(ROUTES), "-", 0, "not run")
    own_of = owners(routines)
    check(manifest, pairs, reached(manifest, within) & dropped)
    edges = call_edges(manifest, within)
    unread = {int(s, 16) for r in routines for s in r["dynamic_sites"]}
    for callee, site in pairs:  # a jump through a register the graph cannot read
        for caller in own_of.get(site, set()) & within if site in unread else ():
            if callee in within - {caller}:
                edges[caller].add(callee)
    tails = tail_edges(routines, within)
    done = lifted()
    rows = order_queue(edges, done, runs, tails)

    own: dict[int, int] = {}  # an instruction counts for the nearest entry below it
    for r in sorted(routines, key=lambda r: int(r["start"], 16)):
        if (e := int(r["start"], 16)) in within:
            for pc in routine_insns(r):
                if pc not in own or own[pc] < e <= pc:
                    own[pc] = e
    size = dict.fromkeys(within, 0)
    for e in own.values():
        size[e] += 1
    rows = batches(rows, {e: edges[e] | tails[e] for e in within}, size)
    hot = warm(run_dir)
    for row in rows:
        row["insns"] = size[row["entry"]]
        row["cold"] = (
            "?" if row["route"] == "-" else "-" if hot[row["entry"]] else "cold"
        )
    return rows, {
        "entries": len(game),
        "inner": len(inner & game),
        "dropped": len(dropped - inner),
        "lifted": len(within & done),
        "to_lift": len(rows),
        "insns": sum(r["insns"] for r in rows),
        "waves": max((r["wave"] for r in rows), default=0),
        "batches": max((r["batch"] for r in rows), default=0),
    }


COLUMNS = (
    "wave",
    "batch",
    "insns",
    "place",
    "cold",
    "route",
    "group",
    "callees",
    "tails",
)


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    ap.add_argument("run_dir", type=Path)
    ap.add_argument("out", type=Path)
    args = ap.parse_args(argv)
    rows, summary = queue(args.run_dir)
    lines = ["entry\t" + "\t".join(COLUMNS)]
    lines += [
        f"${r['entry']:06X}\t" + "\t".join(str(r[c]) for c in COLUMNS) for r in rows
    ]
    args.out.write_text("\n".join(lines) + "\n")
    print("queue: " + ", ".join(f"{k} {v}" for k, v in summary.items()))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
