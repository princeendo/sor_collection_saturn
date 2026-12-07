"""M2.2c lift queue for Streets of Rage 2 (USA): the rest of the game.

    ./invenv.sh python -m tools.decomp.sor2_m22c queue RUN_DIR OUT.tsv

RUN_DIR is ``tools/decomp/sor2_m22c.sh``'s output: the static manifest and,
for each route in ``ROUTES``, ``<route>.first`` (first tick of each
instruction start), ``<route>.ctx`` (game mode and stage per tick) and
``<route>.targets`` (indirect jump targets).

The queue holds every game routine (below the 68000 sound driver at
``$040000``) whose entry some route ran and that is not lifted yet
(``@routine``/``@inside`` tags in ``src/sor2/game/``), leaving out points
inside other code (``sor2_m22b.inner_entries``). Each entry comes after
every entry it calls, so its callees exist as C; mutually recursive entries
form one group. Among entries ready at once, the one the earliest route in
``ROUTES`` reaches first goes first: the two-player route's entries in game
order (Stage 2, then Stage 3 ...), then what only the other routes run.

Each row names the route parity should capture the entry on
(``tests/parity/sor2_parity.sh``'s ``@route``) and its first tick there
(``@from``). Routines no route runs (the M2.2a "static only" batches) are
not in the queue; ``queue`` prints their count.
"""

from __future__ import annotations

import argparse
import heapq
import json
from collections.abc import Mapping, Sequence
from pathlib import Path

from tools.decomp.batches import SOUND_BASE, place, read_ctx
from tools.decomp.sor2_m22b import (call_edges, dispatch_targets, inner_entries, lifted_entries,
                                    read_first, read_targets, scc_groups)

# Capture preference: parity captures an entry on the first route here that
# runs it. "2p-ab-brawl", "join" and "nohold" are sor2_parity.sh's default
# captures; the others need "@route NAME" in the spec.
ROUTES = ("2p-ab-brawl", "nohold", "join", "2p-ms-air", "1p-brawl", "1p-air", "1p-grapple",
          "duel", "continue-gameover", "options")


def first_runs(run_dir: Path, routes: Sequence[str] = ROUTES) -> dict[int, tuple[int, str, int, str]]:
    """Each instruction start any route ran -> (route rank, route, first tick
    there, place in the game) for the first route in ``routes`` that ran it."""
    out: dict[int, tuple[int, str, int, str]] = {}
    for rank, route in enumerate(routes):
        first = read_first(run_dir / f"{route}.first")
        ctx = read_ctx(run_dir / f"{route}.ctx")
        for pc, tick in first.items():
            if pc not in out:
                mode, stage, _ = ctx.get(tick, (0, 0, 0))
                out[pc] = (rank, route, tick, place(mode, stage)[1])
    return out


def order_queue(edges: Mapping[int, set[int]], done: set[int],
                runs: Mapping[int, tuple[int, str, int, str]]) -> list[dict]:
    """The entries of ``edges`` not in ``done``, callees first. Among the
    groups ready at once, the one with the earliest (route rank, tick) of
    any member goes first, then the lowest address."""
    groups, comp = scc_groups(edges)
    callers: dict[int, set[int]] = {e: set() for e in edges}
    for a, bs in edges.items():
        for b in bs:
            callers[b].add(a)
    pending: dict[int, int] = {}
    waiting: dict[int, set[int]] = {g: set() for g in range(len(groups))}
    for g, members in enumerate(groups):
        deps = {comp[c] for e in members for c in edges[e]
                if comp[c] != g and not all(m in done for m in groups[comp[c]])}
        pending[g] = len(deps)
        for d in deps:
            waiting[d].add(g)

    def key(g: int) -> tuple:
        rank, _, tick, _ = min(runs[e] for e in groups[g])
        return (rank, tick, groups[g][0])

    heap = [key(g) + (g,) for g in range(len(groups)) if pending[g] == 0]
    heapq.heapify(heap)
    out: list[dict] = []
    while heap:
        *_, g = heapq.heappop(heap)
        for e in groups[g]:
            if e not in done:
                _, route, tick, where = runs[e]
                out.append({"entry": e, "route": route, "first_tick": tick, "place": where,
                            "group": len(groups[g]), "callees": len(edges[e]),
                            "callers": len(callers[e])})
        for c in waiting[g]:
            pending[c] -= 1
            if pending[c] == 0:
                heapq.heappush(heap, key(c) + (c,))
    return out


def queue(run_dir: Path, routes: Sequence[str] = ROUTES) -> tuple[list[dict], dict]:
    manifest = json.loads((run_dir / "sor2_manifest.json").read_text())
    routines = manifest["routines"]
    runs = first_runs(run_dir, routes)
    pairs = [p for route in routes for p in read_targets(run_dir / f"{route}.targets")]
    inner = inner_entries(routines, dispatch_targets(routines, pairs))
    game = {int(r["start"], 16) for r in routines if int(r["start"], 16) < SOUND_BASE}
    ran = {e for e in game if e in runs}
    within = ran - inner
    edges = call_edges(manifest, within)
    done = lifted_entries()
    rows = order_queue(edges, done, runs)
    summary = {"game_routines": len(game), "ran": len(ran), "inner": len(ran & inner),
               "lifted": len(within & done), "to_lift": len(rows),
               "never_ran": len(game - ran)}
    return rows, summary


COLUMNS = ("entry", "route", "first_tick", "place", "group", "callees", "callers")


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    q = sub.add_parser("queue")
    q.add_argument("run_dir", type=Path)
    q.add_argument("out", type=Path)
    args = ap.parse_args(argv)
    rows, summary = queue(args.run_dir)
    lines = ["rank\t" + "\t".join(COLUMNS)]
    for i, r in enumerate(rows, 1):
        lines.append(f"{i}\t${r['entry']:06X}\t" + "\t".join(str(r[c]) for c in COLUMNS[1:]))
    args.out.write_text("\n".join(lines) + "\n")
    print("queue: " + ", ".join(f"{k} {v}" for k, v in summary.items()))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
