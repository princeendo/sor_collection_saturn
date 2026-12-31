"""M2.2b gate driver: the Stage 1 two-player slice (master plan §8).

The gate: Stage 1 two-player co-op holds 60.0 fps on stock 2 MiB Mednafen
full cache; parity passes for every lifted routine; the frame timeline
(rule 3) is measured against the Genesis reference; and it **fails when**
the Saturn scripted run and ``mdrt``, fed the same two-player script,
diverge in player 2's object state on the tick of the join.

Commands (run by ``tools/decomp/sor2_m22b.sh``):

    sor2_m22b.py scope RUN_DIR             what the slice must lift, and where
                                           Stage 1's per-tick work is
    sor2_m22b.py p2-join WORK [--candidate WRAM]
                                           player 2's object at the join tick:
                                           reference against a candidate's
                                           64 KiB work RAM; without one, the
                                           failure case only
    sor2_m22b.py gate RUN_DIR WORK OUT.json [--candidate WRAM] [--parity FILE]
                                           [--native-run FILE] [--route-run DIR]
                                           [--pictures DIR] [--command C]
    sor2_m22b.py queue RUN_DIR OUT.tsv     the slice's entries not yet lifted,
                                           callees first (``lift_queue``)

``--parity`` is ``tests/parity/sor2_parity.sh``'s report: the parity clause
passes when it ends "parity: PASS" and has a passing "plain" line for every
entry tagged ``@routine`` in ``src/sor2/game/``, and ``--native-run``
(``tests/parity/sor2_native_run.sh``'s report: the reset, the main loop and
every lifted routine run together against the reference tick by tick) ends
"native run: PASS". The reset and the main loop (``@whole-game`` specs) take
their "plain" line from that run.

``scope`` reads, from RUN_DIR: ``sor2_manifest.json`` (``callgraph.py``),
``2p.first`` and ``2p.ctx`` (``run_mdrt --pc-first`` and ``--frame-extra``
on the two-player route), ``join.first`` and ``join.ctx`` (the same on
``tests/parity/scripts/sor2_p2_join.txt``, where player 2 joins mid-game in
Stage 1) and ``stage1.counts`` (``pc_count`` over the route's Stage 1
ticks). The slice is every manifest entry whose first instruction ran before
Stage 2 began (game mode $14, stage word > 0) on the route, or anywhere on
the join script or on the route without the held life (``nohold.first``,
``nohold.ctx`` and ``nohold.targets``: the route cut at NOHOLD_TICKS, where
the players die, continue, enter their initials and the game ends; both
must stay in Stage 1). The clause ``deaths_game_over_to_title`` checks that
route: the reference reaches the best players screen and the title, and
the whole-game native run's "nohold" run passes.

Player 2's object is the 256 bytes at $FFF000 (player 1's is at $FFEF00;
both are the slots ``md_sor2_hold_life`` scans). On the join tick of
``tests/parity/scripts/sor2_p2_join.txt`` (2161) the reference's slot
already differs from the idle script's (``$FFF001``, ``$FFF03B``), so the
clause can fail on that tick.

``--pictures`` is ``tools/saturn/sor2_stage1_pictures.sh``'s directory: for
each tick in ``STAGE1_PICTURE_TICKS``, the host reference's picture
(``host-T.ppm``) and the slice's held picture (``saturn-T.ppm``), both with
both players' life held. The picture clause passes when every pair matches
in every pixel (the 2026-12-06 review: no other clause looks at pixels).
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from collections.abc import Callable, Iterable, Mapping, Sequence
from pathlib import Path
from typing import Any

from tools.decomp.batches import IN_GAME, SOUND_BASE, read_ctx, routine_insns
from tools.saturn.pad_script import Line, parse
from tools.saturn.picture_compare import compare
from tools.saturn.ppm_tools import read_ppm
from tools.saturn.sor2_slice_probe import FRAME_TICKS

REPO = Path(__file__).resolve().parents[2]
ROM = REPO / "local" / "inputs" / "streets-of-rage-2-usa.md"
SCRIPTS = REPO / "tests" / "parity" / "scripts"
SEEDS = REPO / "tools" / "host_ref" / "sor2_lifted_seed" / "sor2"
GAME_SRC = REPO / "src" / "sor2" / "game"
JOIN_TICK = 2161
P2_OBJECT = (0xF000, 0xF100)
WRAM_SIZE = 0x10000
# The frame wait's two polls ($001A4E and $001A6C loops): idle, not work.
FRAME_WAIT_POLLS = frozenset({0x001A4E, 0x001A52, 0x001A6C, 0x001A70})


# --- input scripts ---------------------------------------------------------


def cut_script(lines: Sequence[Line], ticks: int, strip_p2: bool = False) -> str:
    """The first ``ticks`` ticks of a script, as one line of spans.
    ``strip_p2`` drops player 2's buttons (a reader of port 1 only)."""
    out: list[str] = []
    left = ticks
    for line in lines:
        if left == 0:
            break
        n = min(line.ticks, left)
        p2 = "" if strip_p2 else line.p2
        out.append(f"{n}:{line.p1 or '-'}/{p2 or '-'}")
        left -= n
    if left:
        raise ValueError(f"script has {ticks - left} ticks, fewer than {ticks}")
    return " ".join(out) + "\n"


# --- player 2's object at the join tick --------------------------------------


def p2_object_diff(reference: bytes, candidate: bytes) -> list[tuple[int, int, int]]:
    """(address, reference byte, candidate byte) for each byte of player 2's
    object that differs between two 64 KiB work RAM images."""
    for name, image in (("reference", reference), ("candidate", candidate)):
        if len(image) != WRAM_SIZE:
            raise ValueError(f"{name} work RAM is {len(image)} bytes, not {WRAM_SIZE}")
    lo, hi = P2_OBJECT
    return [
        (0xFF0000 + i, reference[i], candidate[i])
        for i in range(lo, hi)
        if reference[i] != candidate[i]
    ]


def mdrt_wram(mdrt: Path, rom: Path, script_text: str, work: Path, name: str) -> bytes:
    """Work RAM after running ``script_text`` on the lag-free reference."""
    script = work / f"{name}.txt"
    script.write_text(script_text)
    image = work / f"{name}.wram"
    run_dir = work / f"run-{name}"
    subprocess.run(["rm", "-rf", str(run_dir)], check=True)
    proc = subprocess.run(
        [
            str(mdrt),
            "--no-ppm",
            "--lag-free",
            "--timing",
            "exact",
            "--wram-final",
            str(image),
            "--script",
            str(script),
            "ntsc-u",
            str(rom),
            str(run_dir),
        ],
        capture_output=True,
        text=True,
    )
    subprocess.run(["rm", "-rf", str(run_dir)], check=True)
    if proc.returncode != 0:
        raise RuntimeError(f"run_mdrt failed: {proc.stderr.strip()}")
    return image.read_bytes()


def p2_join(work: Path, rom: Path, candidate: Path | None) -> dict[str, Any]:
    """The clause on the reference, its failure case, and a candidate if given."""
    mdrt = work / "run_mdrt_ref"
    join = parse((SCRIPTS / "sor2_p2_join.txt").read_text())
    idle = parse((SCRIPTS / "sor2_p2_idle.txt").read_text())
    ref = mdrt_wram(mdrt, rom, cut_script(join, JOIN_TICK), work, "join")
    again = mdrt_wram(mdrt, rom, cut_script(join, JOIN_TICK), work, "join-again")
    idle_img = mdrt_wram(mdrt, rom, cut_script(idle, JOIN_TICK), work, "idle")
    stripped = mdrt_wram(
        mdrt, rom, cut_script(join, JOIN_TICK, strip_p2=True), work, "join-p1only"
    )
    before = mdrt_wram(mdrt, rom, cut_script(join, JOIN_TICK - 1), work, "join-before")
    before_idle = mdrt_wram(
        mdrt, rom, cut_script(idle, JOIN_TICK - 1), work, "idle-before"
    )

    def fmt(diff: Iterable[tuple[int, int, int]]) -> list[str]:
        return [f"${a:06X} {r:02X}/{c:02X}" for a, r, c in diff]

    result: dict[str, Any] = {
        "join_tick": JOIN_TICK,
        "p2_object": (
            f"${0xFF0000 + P2_OBJECT[0]:06X}-${0xFF0000 + P2_OBJECT[1] - 1:06X}"
        ),
        "join_vs_idle_at_join_tick": fmt(p2_object_diff(ref, idle_img)),
        "join_vs_idle_tick_before": fmt(p2_object_diff(before, before_idle)),
        "reference_repeat": fmt(p2_object_diff(ref, again)),
        "failure_case_port1_only": fmt(p2_object_diff(ref, stripped)),
    }
    # The clause has teeth on this tick, the reference is deterministic, and
    # a candidate that ignores port 2 is rejected.
    result["check_sound"] = (
        bool(result["join_vs_idle_at_join_tick"])
        and not result["join_vs_idle_tick_before"]
        and not result["reference_repeat"]
    )
    result["failure_case_rejected"] = bool(result["failure_case_port1_only"])
    if candidate is None:
        result["candidate"] = None
        result["candidate_agrees"] = None
    else:
        diff = p2_object_diff(ref, candidate.read_bytes())
        result["candidate"] = str(candidate)
        result["candidate_diff"] = fmt(diff)
        result["candidate_agrees"] = not diff
    return result


# --- slice scope and per-tick work -------------------------------------------


def read_first(path: Path) -> dict[int, int]:
    out: dict[int, int] = {}
    for line in path.read_text().splitlines():
        pc, tick = line.split()
        out[int(pc, 16)] = int(tick)
    return out


def read_counts(path: Path) -> dict[int, int]:
    out: dict[int, int] = {}
    for line in path.read_text().splitlines():
        pc, n = line.split()
        out[int(pc, 16)] = int(n)
    return out


def stage1_window(ctx: Mapping[int, tuple[int, int, int]]) -> tuple[int, int]:
    """(first tick in game, first tick of Stage 2)."""
    in_game = [t for t, (mode, _, _) in ctx.items() if mode == IN_GAME]
    later = [t for t, (mode, stage, _) in ctx.items() if mode == IN_GAME and stage > 0]
    if not in_game or not later:
        raise ValueError("the route does not reach Stage 1 and then Stage 2")
    return min(in_game), min(later)


def seed_entries(seed_dir: Path = SEEDS) -> set[int]:
    return {
        int(m.group(1), 16)
        for f in seed_dir.glob("sor2_0*.c")
        if (m := re.fullmatch(r"sor2_([0-9a-f]{6})\.c", f.name))
    }


def lifted_entries(game_dir: Path = GAME_SRC) -> set[int]:
    """Entries tagged ``@routine $XXXXXX`` in src/sor2/game/ (none until lifted),
    and ``@inside $XXXXXX``: an entry lifted inside a tagged routine and
    checked through that routine's spec (one that returns to its caller's
    caller, or a shared tail), so it has no spec of its own."""
    out: set[int] = set()
    if game_dir.is_dir():
        for f in game_dir.rglob("*.c"):
            out |= {
                int(h, 16)
                for h in re.findall(
                    r"@(?:routine|inside) \$([0-9A-Fa-f]{6})", f.read_text()
                )
            }
    return out


def cold_code_clause(hot: Sequence[int], game_dir: Path = GAME_SRC) -> dict[str, Any]:
    """The files marked ``SOR2_COLD_CODE`` (compiled for size on the Saturn,
    sor2_game.h) hold none of ``hot``, the entries doing 99% of Stage 1's
    work (``hot_set``): a hot entry compiled for size would cost frame time."""
    hot_set_ = set(hot)
    cold, hot_in_cold = [], []
    if game_dir.is_dir():
        for f in sorted(game_dir.glob("*.c")):
            text = f.read_text()
            if not re.search(r"^SOR2_COLD_CODE$", text, re.M):
                continue
            cold.append(f.name)
            tagged = {
                int(h, 16)
                for h in re.findall(r"@(?:routine|inside) \$([0-9A-Fa-f]{6})", text)
            }
            hot_in_cold += [f"{f.name}: ${e:06X}" for e in sorted(tagged & hot_set_)]
    return {
        "pass": not hot_in_cold,
        "cold_files": len(cold),
        "hot_entries": len(hot_set_),
        "hot_in_cold_files": hot_in_cold,
    }


def inside_entries(game_dir: Path = GAME_SRC) -> dict[int, set[int]]:
    """Each ``@inside $XXXXXX`` entry and the ``@routine`` entries of its file:
    it has no spec, and its parity is theirs."""
    out: dict[int, set[int]] = {}
    if game_dir.is_dir():
        for f in game_dir.rglob("*.c"):
            text = f.read_text()
            routines = {
                int(h, 16) for h in re.findall(r"@routine \$([0-9A-Fa-f]{6})", text)
            }
            for h in re.findall(r"@inside \$([0-9A-Fa-f]{6})", text):
                out.setdefault(int(h, 16), set()).update(routines)
    return out


def slice_scope(
    routines: Sequence[dict[str, Any]], first: Mapping[int, int], end_tick: int
) -> dict[str, Any]:
    game: set[int] = set()
    sound: set[int] = set()
    insns: set[int] = set()
    for r in routines:
        entry = int(r["start"], 16)
        if first.get(entry, end_tick) < end_tick:
            (sound if entry >= SOUND_BASE else game).add(entry)
            insns |= routine_insns(r)
    return {
        "entries": len(game) + len(sound),
        "game_entries": len(game),
        "sound_driver_entries": len(sound),
        "instructions_in_entries": len(insns),
        "instruction_starts_executed": sum(1 for t in first.values() if t < end_tick),
        "entry_set": sorted(game | sound),
    }


# Entries the 68000 code calls or vectors to, and those named to callgraph.py.
ENTRY_HOWS = ("call", "vector", "extra")


def read_targets(path: Path) -> list[tuple[int, int]]:
    """(target, source) pairs of tools/decomp/pc_targets.c's output."""
    out = []
    for line in path.read_text().splitlines():
        target, source, _ = line.split()
        out.append((int(target, 16), int(source, 16)))
    return out


def owners(routines: Sequence[dict[str, Any]]) -> dict[int, set[int]]:
    """Each decoded instruction's entries."""
    out: dict[int, set[int]] = {}
    for r in routines:
        start = int(r["start"], 16)
        for pc in routine_insns(r):
            out.setdefault(pc, set()).add(start)
    return out


def dispatch_targets(
    routines: Sequence[dict[str, Any]], pairs: Iterable[tuple[int, int]]
) -> set[int]:
    """Targets of a run's indirect JMP or JSR made from other code: no entry
    holds both the jump and its target. A jump table inside one routine
    is lifted with it; a target reached from another routine (a mode
    table read by the main loop) needs a C function of its own."""
    own = owners(routines)
    return {t for t, s in pairs if not own.get(s, set()) & own.get(t, set())}


def table_pairs(manifest: Mapping[str, Any]) -> list[tuple[int, int]]:
    """(target, site) of each jump through a table that the code shows, for
    dispatch_targets: some states of an object may run in no route."""
    held = owners(manifest["routines"])
    return [
        (int(e, 16), s)
        for t in manifest.get("tables", ())
        for s in (int(x, 16) for x in t["sites"])
        if s in held
        for e in t["entries"]
    ]


def inner_entries(
    routines: Sequence[dict[str, Any]], dispatched: Iterable[int] = ()
) -> set[int]:
    """Entries that are only a point inside other code: found as a pointer
    in data (not as a call or vector target), with their first instruction
    inside a routine that is called or vectored to, or inside a lower entry
    of the same code (the decoder found the same instructions from both).
    Lifting the code that holds them covers them; a handler a dispatch
    table reaches is lifted with its dispatcher. A target another routine's
    indirect jump reached in a run (`dispatched`) is never inner."""
    keep = set(dispatched)
    owner: dict[int, list[tuple[int, bool]]] = {}
    for r in routines:
        start = int(r["start"], 16)
        called = r.get("how", "call") in ENTRY_HOWS
        for pc in routine_insns(r):
            owner.setdefault(pc, []).append((start, called))
    out: set[int] = set()
    for r in routines:
        start = int(r["start"], 16)
        if r.get("how", "call") in ENTRY_HOWS or start in keep:
            continue
        if any(
            s != start and (called or s < start) for s, called in owner.get(start, ())
        ):
            out.add(start)
    return out


def hot_set(
    routines: Sequence[dict[str, Any]],
    counts: Mapping[int, int],
    ticks: int,
    seeds: set[int],
) -> dict[str, Any]:
    """Stage 1's executed instructions per tick, owned by routine entry.

    An instruction several entries share belongs to the lowest entry that
    holds it (shared state-handler tails count once). The frame wait's polls
    are idle and left out."""
    owner: dict[int, int] = {}
    for r in sorted(routines, key=lambda r: int(r["start"], 16)):
        entry = int(r["start"], 16)
        for pc in routine_insns(r):
            owner.setdefault(pc, entry)
    per: dict[int, int] = {}
    unowned = 0
    for pc, n in counts.items():
        if pc in FRAME_WAIT_POLLS:
            continue
        o = owner.get(pc)
        if o is None:
            unowned += n
        else:
            per[o] = per.get(o, 0) + n
    total = sum(per.values()) + unowned
    ranked = sorted(per.items(), key=lambda kv: (-kv[1], kv[0]))
    quantiles: dict[str, int] = {}
    acc = 0
    for i, (_, n) in enumerate(ranked, 1):
        acc += n
        for q in (0.5, 0.8, 0.9, 0.95, 0.99):
            if f"{q:.2f}" not in quantiles and acc >= q * total:
                quantiles[f"{q:.2f}"] = i
    n99 = quantiles.get("0.99", len(ranked))
    return {
        "ticks": ticks,
        "non_idle_instructions_per_tick_mean": round(total / ticks, 1),
        "unowned_instructions": unowned,
        "owning_entries": len(per),
        "entries_for_share": quantiles,
        "seed_share": round(sum(n for e, n in per.items() if e in seeds) / total, 4),
        "sound_driver_share": round(
            sum(n for e, n in per.items() if e >= SOUND_BASE) / total, 4
        ),
        "hot_99": [
            {"entry": f"${e:06X}", "per_tick": round(n / ticks, 1), "seed": e in seeds}
            for e, n in ranked[:n99]
        ],
    }


def slice_first(run_dir: Path) -> dict[int, int]:
    """The route's first tick of each instruction start, with those the
    join script and the route without the held life run at tick 0: in the
    slice (both must stay in Stage 1)."""
    first = read_first(run_dir / "2p.first")
    for name, what in (
        ("join", "the join script"),
        ("nohold", "the route without the held life"),
    ):
        if any(
            mode == IN_GAME and stage > 0
            for mode, stage, _ in read_ctx(run_dir / f"{name}.ctx").values()
        ):
            raise ValueError(f"{what} leaves Stage 1")
        for pc in read_first(run_dir / f"{name}.first"):
            first[pc] = 0
    return first


def scope(run_dir: Path) -> dict[str, Any]:
    routines = json.loads((run_dir / "sor2_manifest.json").read_text())["routines"]
    ctx = read_ctx(run_dir / "2p.ctx")
    start, end = stage1_window(ctx)
    first = slice_first(run_dir)
    seeds = seed_entries()
    sc = slice_scope(routines, first, end)
    entry_set = set(sc.pop("entry_set"))
    sc["seed_entries_in_slice"] = len(seeds & entry_set)
    sc["to_lift_beyond_seeds"] = len(entry_set - seeds)
    hot = hot_set(routines, read_counts(run_dir / "stage1.counts"), end - start, seeds)
    return {
        "stage1_ticks": [start, end],
        "manifest_entries": len(routines),
        "slice": sc,
        "stage1_work": hot,
    }


def call_edges(manifest: Mapping[str, Any], within: set[int]) -> dict[int, set[int]]:
    """Caller entry -> callee entries, both in ``within``: static calls (each
    routine's call sites, owned by every routine holding the site) and
    jump or pointer tables (from every routine holding a site that reads
    the table to every routine the table names). Calls through pointers
    kept in RAM are not seen: their targets have no caller here."""
    routines = manifest["routines"]
    owners: dict[int, list[int]] = {}
    for r in routines:
        entry = int(r["start"], 16)
        for pc in routine_insns(r):
            owners.setdefault(pc, []).append(entry)
    starts = {int(r["start"], 16) for r in routines}
    edges: dict[int, set[int]] = {e: set() for e in within}

    def link(site: int, callee: int) -> None:
        if callee not in within:
            return
        for caller in owners.get(site, ()):
            if caller in within and caller != callee:
                edges[caller].add(callee)

    for r in routines:
        for site in r["callers"]:
            link(int(site, 16), int(r["start"], 16))
    for t in manifest.get("tables", []):
        targets = [e for e in (int(x, 16) for x in t["entries"]) if e in starts]
        for site in t["sites"]:
            for callee in targets:
                link(int(site, 16), callee)
    return edges


def scc_groups(edges: Mapping[int, set[int]]) -> tuple[list[list[int]], dict[int, int]]:
    """Strongly connected components of ``edges`` (Tarjan, iterative), callees
    first: each group's member list, sorted, and each node's group index."""
    nodes = sorted(edges)
    index: dict[int, int] = {}
    low: dict[int, int] = {}
    on: set[int] = set()
    stack: list[int] = []
    comp: dict[int, int] = {}
    groups: list[list[int]] = []
    counter = 0
    for root in nodes:
        if root in index:
            continue
        work = [(root, iter(sorted(edges[root])))]
        index[root] = low[root] = counter
        counter += 1
        stack.append(root)
        on.add(root)
        while work:
            v, it = work[-1]
            w = next(it, None)
            if w is not None:
                if w not in index:
                    index[w] = low[w] = counter
                    counter += 1
                    stack.append(w)
                    on.add(w)
                    work.append((w, iter(sorted(edges[w]))))
                elif w in on:
                    low[v] = min(low[v], index[w])
                continue
            work.pop()
            if work:
                low[work[-1][0]] = min(low[work[-1][0]], low[v])
            if low[v] == index[v]:
                group = []
                while True:
                    w = stack.pop()
                    on.discard(w)
                    comp[w] = len(groups)
                    group.append(w)
                    if w == v:
                        break
                groups.append(sorted(group))
    return groups, comp


def lift_queue(
    edges: Mapping[int, set[int]],
    per_tick: Mapping[int, float],
    done: set[int],
    seeds: set[int],
) -> list[dict[str, Any]]:
    """The entries of ``edges`` not in ``done``, each after every entry it
    calls (callees first). Mutually recursive entries form one group, lifted
    together. The 68000 sound driver's entries come after the game's:
    ``Streamed`` mode, which the slice ships, replaces most of their work
    (known unknowns). Among the groups ready at once, the one whose hottest
    transitive caller (or itself) has the most Stage 1 instructions per tick
    goes first, so the work under hot dispatchers comes early; then its own
    work, then the lowest address."""
    import heapq

    nodes = sorted(edges)
    groups, comp = scc_groups(edges)
    callers: dict[int, set[int]] = {e: set() for e in nodes}
    for a, bs in edges.items():
        for b in bs:
            callers[b].add(a)
    # Hottest transitive caller, itself included.
    weight = {e: per_tick.get(e, 0.0) for e in nodes}
    order = sorted(range(len(groups)), reverse=True)  # Tarjan emits callees first
    for g in order:
        top = max(weight[e] for e in groups[g])
        for e in groups[g]:
            for c in callers[e]:
                if comp[c] != g:
                    top = max(top, weight[c])
        for e in groups[g]:
            weight[e] = top
    pending: dict[int, int] = {}
    group_callers: dict[int, set[int]] = {g: set() for g in range(len(groups))}
    for g, members in enumerate(groups):
        deps = {
            comp[c]
            for e in members
            for c in edges[e]
            if comp[c] != g and not all(m in done for m in groups[comp[c]])
        }
        pending[g] = len(deps)
        for d in deps:
            group_callers[d].add(g)

    def key(g: int) -> tuple[bool, float, float, int]:
        members = groups[g]
        return (
            members[0] >= SOUND_BASE,
            -weight[members[0]],
            -max(per_tick.get(e, 0.0) for e in members),
            members[0],
        )

    heap = [(*key(g), g) for g in range(len(groups)) if pending[g] == 0]
    heapq.heapify(heap)
    out: list[dict[str, Any]] = []
    while heap:
        *_, g = heapq.heappop(heap)
        for e in groups[g]:
            if e not in done:
                out.append(
                    {
                        "entry": e,
                        "per_tick": round(per_tick.get(e, 0.0), 1),
                        "under": round(weight[e], 1),
                        "kind": "sound"
                        if e >= SOUND_BASE
                        else ("seed" if e in seeds else "game"),
                        "group": len(groups[g]),
                        "callees": len(edges[e]),
                        "callers": len(callers[e]),
                    }
                )
        for c in group_callers[g]:
            pending[c] -= 1
            if pending[c] == 0:
                heapq.heappush(heap, (*key(c), c))
    return out


def run_dispatch(run_dir: Path, routines: Sequence[dict[str, Any]]) -> set[int]:
    """Cross-routine indirect targets of the two-player route to Stage 1's
    end, the join script and the route without the held life
    (sor2_m22b.sh writes all three)."""
    pairs = [
        p
        for name in ("2p", "join", "nohold")
        for p in read_targets(run_dir / f"{name}.targets")
    ]
    return dispatch_targets(routines, pairs)


def queue(run_dir: Path) -> list[dict[str, Any]]:
    manifest = json.loads((run_dir / "sor2_manifest.json").read_text())
    routines = manifest["routines"]
    start, end = stage1_window(read_ctx(run_dir / "2p.ctx"))
    first = slice_first(run_dir)
    within = set(slice_scope(routines, first, end)["entry_set"])
    seeds = seed_entries()
    hot = hot_set(routines, read_counts(run_dir / "stage1.counts"), end - start, seeds)
    per_tick = {int(h["entry"][1:], 16): h["per_tick"] for h in hot["hot_99"]}
    edges = call_edges(manifest, within)
    # A game entry's call into the sound driver becomes a native audio
    # request (sat_audio), not a call of the lifted driver: no ordering.
    for caller, callees in edges.items():
        if caller < SOUND_BASE:
            callees -= {c for c in callees if c >= SOUND_BASE}
    return lift_queue(
        edges,
        per_tick,
        lifted_entries() | inner_entries(routines, run_dispatch(run_dir, routines)),
        seeds,
    )


def parity_clause(
    lifted: set[int],
    report: Path | None,
    native_report: Path | None = None,
    inside: Mapping[int, set[int]] | None = None,
) -> dict[str, Any]:
    """The parity clause from tests/parity/sor2_parity.sh's report and the
    whole-game native run's (tests/parity/sor2_native_run.sh), which must
    end "native run: PASS". An ``@inside`` entry (``inside``: entry to the
    routines of its file) has no spec: it passes when one of them passes."""
    inside = inside or {}
    if not lifted:
        return {"pass": None, "lifted_entries": 0}
    if report is None or not report.exists():
        return {"pass": False, "lifted_entries": len(lifted), "why": "no parity report"}
    lines = report.read_text().splitlines()
    passing = {
        int(m.group(1), 16)
        for line in lines
        if (m := re.match(r"([0-9A-Fa-f]{6}) plain pass:", line))
    }
    missing = sorted(
        e
        for e in lifted
        if e not in passing and not (e in inside and inside[e] & passing)
    )
    native = (
        native_report.read_text().splitlines()
        if native_report is not None and native_report.exists()
        else []
    )
    native_ok = bool(native) and native[-1] == "native run: PASS"
    ok = bool(lines) and lines[-1] == "parity: PASS" and not missing and native_ok
    out: dict[str, Any] = {
        "pass": ok,
        "lifted_entries": len(lifted),
        "report": lines,
        "native_run": native,
    }
    if missing:
        out["missing"] = [f"${e:06X}" for e in missing]
    if not native_ok:
        out["why"] = (
            "the whole-game native run does not pass"
            if native
            else "no native run report"
        )
    return out


# Colin's decision (2026-12-05, D-112): the two whole-plane redraw ticks of
# Stage 1, where the Genesis itself runs 3.6-6.4 frames long behind a faded
# (black) palette, may commit late on the Saturn for now; tracked to revisit.
# Probe frame numbers are route tick numbers (a lost tick keeps its number).
ACCEPTED_LATE_FRAMES = frozenset({8992, 13414})
# An accepted late frame may miss one VBlank, not two: its busy (logic, pad
# step and build, FRT ticks) stays under two frames. Colin accepted 8992
# (152%) and 13414 (134%), 2026-12-05.
ACCEPTED_LATE_MAX_FRAMES = 2.0
# Version 6 keeps the heavy frames (late, lost, busy) whole: the accepted
# late frames' busy comes from there (heavy.csv).
ROUTE_PROBE_VERSION = 6
# Rule 3: frame n's pad sample is shown at V(n+1). A sample shown a frame
# later (V(n+2)) is 1.5 frames or more from it to the plane latch.
TIMELINE_MAX_FRAMES = 1.5
# Against the Genesis reference: no added frame, so the Saturn's sample to
# V(n+1) stays under half a frame more than the Genesis's.
TIMELINE_MAX_ADDED_FRAMES = 0.5
# Genesis NTSC frame: 262 lines of 3,420 master clocks.
MD_FRAME_MCLK = 262 * 3420


def read_display(path: Path) -> dict[int, bool]:
    """tick -> VDP register 1's display bit, from the same --frame-extra log
    (its second field is the VDP registers, register 0 first)."""
    out: dict[int, bool] = {}
    for line in path.read_text().splitlines():
        f = line.split()
        out[int(f[0])] = bool(int(f[1][2:4], 16) & 0x40)
    return out


def stage1_play(
    ctx: Mapping[int, tuple[int, int, int]], display: Mapping[int, bool]
) -> tuple[int, int]:
    """Stage 1's play on the reference: from its first tick with the display
    on to the tick before Stage 2 (the stage's load, display off, is not)."""
    start, end = stage1_window(ctx)
    on = [t for t in range(start, end) if display.get(t)]
    if not on:
        raise ValueError("the display is never on in Stage 1")
    return on[0], end


def read_heavy_busy(path: Path) -> dict[int, int]:
    """frame -> busy (FRT ticks) of each heavy frame in a route run's
    heavy.csv (tools/saturn/sor2_slice_probe.py frames --heavy)."""
    if not path.is_file():
        return {}
    lines = path.read_text().splitlines()
    if not lines:
        return {}
    cols = lines[0].split(",")
    fi, bi = cols.index("frame"), cols.index("busy")
    return {
        int(r[fi]): int(r[bi]) for r in (line.split(",") for line in lines[1:] if line)
    }


def read_native_lost(report: Path | None) -> list[int] | None:
    """The route's lost ticks in the host native run's report (the
    reference's lag ticks: the run fails on any lost-tick mismatch)."""
    if report is None or not report.is_file():
        return None
    m = re.search(r"^route lost ticks: ([\d ]*)$", report.read_text(), re.M)
    return [int(x) for x in m.group(1).split()] if m else None


def genesis_latency(
    pads: Path | None, window: tuple[int, int]
) -> dict[str, Any] | None:
    """The Genesis reference's pad sample to V(n+1), in frames, over frames
    [first, end): from run_mdrt --pad-log (the first pad data port read of
    each frame, master clocks after its VBlank start) to the next VBlank
    start, where the VBlank handler sends the logic's VDP state out (the
    reference's lag ticks, which the 60 fps clause matches, aside)."""
    if pads is None or not pads.is_file():
        return None
    at: dict[int, int] = {}
    for line in pads.read_text().splitlines():
        f = line.split()
        at[int(f[0])] = int(f[1])
    first, end = window
    lat = [1.0 - at[f] / MD_FRAME_MCLK for f in range(first, end) if f in at]
    if not lat:
        return None
    return {
        "frames": [first, end - 1],
        "samples": len(lat),
        "missing": (end - first) - len(lat),
        "mean": round(sum(lat) / len(lat), 4),
        "min": round(min(lat), 4),
        "max": round(max(lat), 4),
    }


def read_route_run(summary: Path) -> dict[str, Any]:
    """The figures of a Saturn route run (tools/saturn/sor2_slice_run.sh's
    summary.txt, from tools/saturn/sor2_slice_probe.py summary, and the
    heavy frames' busy from heavy.csv beside it)."""
    text = summary.read_text()

    def one(pattern: str, cast: Callable[[str], Any] = int) -> Any:
        m = re.search(pattern, text, re.M)
        return cast(m.group(1)) if m else None

    def listed(pattern: str) -> list[int] | None:
        m = re.search(pattern, text, re.M)
        return [int(x) for x in re.findall(r"\d+", m.group(1))] if m else None

    return {
        "probe_version": one(r"^probe version (\d+)"),
        "route_ticks": one(r"route ticks (\d+)"),
        "late": one(r"^late commits (\d+)"),
        "late_listed": listed(r"^late commits \d+\s+listed: \[([^\]]*)\]"),
        "v1_dropped": one(r"^VDP1 lists dropped[^:]*\): (\d+)"),
        "starves": one(r"^stream: .*\bstarves (\d+)"),
        "lost": listed(r"^lost ticks .*frames: \[([^\]]*)\]"),
        # The mean in FRT ticks, not the summary's two-decimal frames.
        "latency_frames": (lambda t: None if t is None else round(t / FRAME_TICKS, 4))(
            one(r"plane latch\), ticks: mean ([0-9.]+)", float)
        ),
        "pads_fresh": one(r"^pads: new SMPC results at (\d+) of"),
        "pad_steps": one(r"^pads: new SMPC results at \d+ of (\d+) pad steps"),
        "plots_seen": one(r"^VDP1: first plot end seen for (\d+) of"),
        "plots_before": one(r"ended before V\(n\+1\) in (\d+) frames"),
        "heavy_busy": read_heavy_busy(summary.with_name("heavy.csv")),
    }


def fps_clause(
    run: Mapping[str, Any] | None,
    play: tuple[int, int],
    accepted: frozenset[int] = ACCEPTED_LATE_FRAMES,
    reference_lost: Sequence[int] | None = None,
) -> dict[str, Any]:
    """Stage 1 two-player co-op holds 60.0 fps: the Saturn route run (no
    cartridge: stock 2 MiB, probe version 6 or later) plays all of Stage 1,
    every commit in Stage 1's play is on time except the accepted frames,
    each accepted late frame misses one VBlank at most (busy under
    ACCEPTED_LATE_MAX_FRAMES), no VDP1 list is dropped, the stream never
    starves, and the logic loses exactly the reference's lag ticks (the host
    native run's route lost ticks). Failure cases, each rejected: one more
    late frame in the play; an accepted late frame at the busy bound; one
    lost tick missing."""
    if run is None:
        return {"pass": None, "why": "no Saturn route run (ROUTE_RUN)"}
    first, end = play
    bound = int(ACCEPTED_LATE_MAX_FRAMES * FRAME_TICKS)

    def judge(
        late: Sequence[int], heavy: Mapping[int, int], lost: Sequence[int] | None
    ) -> dict[str, Any]:
        out: dict[str, Any] = {
            "stage1_play_frames": [first, end - 1],
            "accepted": sorted(accepted),
        }
        whys = []
        if (run["probe_version"] or 0) < ROUTE_PROBE_VERSION:
            whys.append(
                f"probe version {run['probe_version']}, "
                f"needs {ROUTE_PROBE_VERSION} (heavy frames)"
            )
        if run["starves"] is None:
            whys.append("the summary lacks the stream's starves")
        elif run["starves"]:
            whys.append(f"the stream starved {run['starves']} times")
        out["lost_ticks"] = lost
        if reference_lost is None:
            whys.append(
                "no reference lost ticks (the host native run's route lost ticks)"
            )
        elif lost is None or list(lost) != list(reference_lost):
            whys.append(
                f"lost ticks {lost} are not the reference's {list(reference_lost)}"
            )
        if (
            run["late"] is None
            or run["late_listed"] is None
            or run["v1_dropped"] is None
        ):
            whys.append("the summary lacks the late commits or VDP1 drops")
        else:
            if len(run["late_listed"]) < run["late"]:
                whys.append(
                    f"only {len(run['late_listed'])} of {run['late']} "
                    "late commits are listed"
                )
            if (run["route_ticks"] or 0) < end:
                whys.append(
                    f"the run stopped at route tick {run['route_ticks']}, "
                    f"before Stage 1's end ({end})"
                )
            if run["v1_dropped"]:
                whys.append(f"{run['v1_dropped']} VDP1 lists dropped")
        in_play = sorted(f for f in late if first <= f < end)
        out["late_in_play"] = in_play
        out["late_not_accepted"] = [f for f in in_play if f not in accepted]
        if out["late_not_accepted"]:
            whys.append(f"late commits in Stage 1's play: {out['late_not_accepted']}")
        out["accepted_late_busy_pct"] = {}
        for f in in_play:
            if f not in accepted:
                continue
            busy = heavy.get(f)
            out["accepted_late_busy_pct"][str(f)] = (
                None if busy is None else round(100 * busy / FRAME_TICKS, 1)
            )
            if busy is None:
                whys.append(
                    f"accepted late frame {f}: busy not recorded (heavy frames)"
                )
            elif busy >= bound:
                whys.append(
                    f"accepted late frame {f}: busy {100 * busy / FRAME_TICKS:.0f}%, "
                    f"bound {100 * ACCEPTED_LATE_MAX_FRAMES:.0f}%"
                )
        out["pass"] = not whys
        if whys:
            out["why"] = "; ".join(whys)
        return out

    late = run["late_listed"] or []
    heavy = run.get("heavy_busy") or {}
    lost = run["lost"]
    out = judge(late, heavy, lost)
    spare = next(f for f in range(first, end) if f not in accepted and f not in late)
    in_play_accepted = [f for f in late if first <= f < end and f in accepted]
    cases = {"one_more_late_frame": judge([*late, spare], heavy, lost)["pass"] is False}
    if in_play_accepted:
        f = in_play_accepted[0]
        cases["accepted_frame_at_busy_bound"] = (
            judge(late, {**heavy, f: bound}, lost)["pass"] is False
        )
    if lost:
        cases["one_lost_tick_missing"] = judge(late, heavy, lost[1:])["pass"] is False
    out["failure_cases"] = cases
    out["failure_case_rejected"] = all(cases.values())
    out["pass"] = out["pass"] and out["failure_case_rejected"]
    return out


def timeline_clause(
    run: Mapping[str, Any] | None, genesis: Mapping[str, Any] | None = None
) -> dict[str, Any]:
    """Rule 3's timeline measured against the Genesis reference: the Saturn
    shows frame n's sample at V(n+1), every pad step had new SMPC results,
    every VDP1 plot in the frame log ends before V(n+1), and the Saturn's
    sample to V(n+1) is under TIMELINE_MAX_ADDED_FRAMES more than the
    Genesis's (``genesis_latency`` over the same frames). Failure cases,
    each rejected: a sample shown a frame later; one pad step without new
    results."""
    if run is None:
        return {"pass": None, "why": "no Saturn route run (ROUTE_RUN)"}

    def judge(latency: float | None, fresh: int | None) -> list[str]:
        whys = []
        if latency is None or latency >= TIMELINE_MAX_FRAMES:
            whys.append(
                f"sample to V(n+1) {latency} frames, at most {TIMELINE_MAX_FRAMES}"
            )
        if genesis is None:
            whys.append("no Genesis pad sample timing (run_mdrt --pad-log)")
        elif (
            latency is not None
            and latency - genesis["mean"] >= TIMELINE_MAX_ADDED_FRAMES
        ):
            whys.append(
                f"sample to V(n+1) {latency} frames "
                f"against the Genesis's {genesis['mean']}"
            )
        if fresh is None or run["pad_steps"] is None or fresh != run["pad_steps"]:
            whys.append(f"new SMPC results at {fresh} of {run['pad_steps']} pad steps")
        if not (run["plots_seen"] and run["plots_before"] == run["plots_seen"]):
            whys.append(
                f"VDP1 plots before V(n+1) {run['plots_before']} of {run['plots_seen']}"
            )
        return whys

    lat, fresh = run["latency_frames"], run["pads_fresh"]
    whys = judge(lat, fresh)
    out: dict[str, Any] = {
        "sample_to_plane_latch_frames": lat,
        "genesis": genesis,
        "added_frames": None
        if lat is None or genesis is None
        else round(lat - genesis["mean"], 4),
        "pads_fresh": fresh,
        "pad_steps": run["pad_steps"],
        "vdp1_plots_seen": run["plots_seen"],
        "vdp1_plots_before_next_vblank": run["plots_before"],
    }
    cases = {
        "sample_a_frame_later": bool(judge((lat or 0.0) + 1.0, fresh)),
        "one_pad_step_stale": bool(judge(lat, (fresh or 1) - 1)),
    }
    out["failure_cases"] = cases
    out["failure_case_rejected"] = all(cases.values())
    out["pass"] = not whys and out["failure_case_rejected"]
    if whys:
        out["why"] = "; ".join(whys)
    return out


# The two-player route without the held life (the players' deaths,
# continues, initials entry and the best players screen, back to the
# title): the ticks it runs, 0 to NOHOLD_TICKS - 1. The title shows from
# tick 44701; the demo ($005DB4, outside the slice) starts at 45390.
NOHOLD_TICKS = 45300
ROUTE = REPO / "research" / "m2.2a-routes" / "2p-ab-brawl.txt"
# Ticks of that route whose held picture must equal the host reference's:
# player 1's continue prompt, the best players screen (K.O. counts) and the
# title after the game over.
NOHOLD_PICTURE_TICKS = (18000, 42900, 45000)
GAME_OVER = 0x28
TITLE = 0x04


def nohold_script(route: str, ticks: int = NOHOLD_TICKS) -> str:
    """The route cut to ``ticks`` (run_mdrt runs exactly a script's spans):
    the script for the route without the held life."""
    return (
        f"# The M2.2a route cut at tick {ticks} "
        "(tools/decomp/sor2_m22b.py nohold-script).\n" + cut_script(parse(route), ticks)
    )


def nohold_clause(
    ctx: Mapping[int, tuple[int, int, int]],
    native_report: Path | None,
    pictures: Path | None = None,
) -> dict[str, Any]:
    """The route without the held life (NOHOLD_TICKS ticks): on the
    reference it plays Stage 1, then the best players screen (mode $28),
    then the title (mode 4), never leaving Stage 1; the whole-game native
    run matches it tick by tick (its "nohold pass:" line); and the slice's
    held pictures at NOHOLD_PICTURE_TICKS (``pictures``, from
    ``NOHOLD=1 tools/saturn/sor2_stage1_pictures.sh``) equal the host's in
    every pixel. Without ``pictures`` the clause is open."""
    ticks = sorted(ctx)
    modes = [ctx[t][0] for t in ticks]
    whys = []
    if len(ticks) < NOHOLD_TICKS:
        whys.append(f"the reference ran {len(ticks)} ticks, not {NOHOLD_TICKS}")
    if any(mode == IN_GAME and stage > 0 for mode, stage, _ in ctx.values()):
        whys.append("the route leaves Stage 1")
    play = modes.index(IN_GAME) if IN_GAME in modes else None
    over = (
        modes.index(GAME_OVER, play)
        if play is not None and GAME_OVER in modes[play:]
        else None
    )
    title = (
        modes.index(TITLE, over) if over is not None and TITLE in modes[over:] else None
    )
    if over is None:
        whys.append("no best players screen (mode $28) after play")
    elif title is None:
        whys.append("no title (mode 4) after the best players screen")
    native = (
        native_report.read_text().splitlines()
        if native_report is not None and native_report.exists()
        else []
    )
    line = next((x for x in native if x.startswith("nohold ")), None)
    if line is None or not line.startswith("nohold pass:"):
        whys.append("the native run does not pass the route without the held life")
    shown = picture_clause(pictures, NOHOLD_PICTURE_TICKS)
    if shown["pass"] is False:
        whys.append("a picture differs: " + shown.get("why", ""))
    out: dict[str, Any] = {
        "pass": False if whys else (True if shown["pass"] else None),
        "ticks": len(ticks),
        "game_over_tick": ticks[over] if over is not None else None,
        "title_tick": ticks[title] if title is not None else None,
        "native_run": line,
        "pictures": {k: v for k, v in shown.items() if k != "pass"},
    }
    if shown["pass"] is None:
        whys.append("no pictures of the route without the held life (NOHOLD_PICTURES)")
    if whys:
        out["why"] = "; ".join(whys)
    return out


# Stage 1 play ticks whose held picture must equal the host reference's.
# 4260 and 15230 kept stale sprites on lines 197-223 before the bottom-row
# clear (D-113); 7462 is Stage 1's busiest frame.
STAGE1_PICTURE_TICKS = (4260, 7462, 15230)
# sor2_slice_picture.sh crops the capture to 320x240 with the 320x224
# picture 8 lines down.
PICTURE_OFFSET = (0, 8)
# The failure case: one stale pixel on a line the VBlank erase misses.
PICTURE_FAILURE_PIXEL = (160, 210)


def picture_clause(
    pictures: Path | None, ticks: Sequence[int] = STAGE1_PICTURE_TICKS
) -> dict[str, Any]:
    """The slice shows what the reference shows during Stage 1 play: at each
    tick the held Saturn picture equals the host reference's in every pixel.
    Failure case: the first pair with one bottom-line pixel changed (a stale
    sprite pixel) is rejected."""
    if pictures is None:
        return {"pass": None, "why": "no Stage 1 pictures (PICTURES)"}
    out: dict[str, Any] = {"ticks": list(ticks), "mismatched": {}, "missing": []}
    sample = None
    for t in ticks:
        host_path, sat_path = pictures / f"host-{t}.ppm", pictures / f"saturn-{t}.ppm"
        if not (host_path.is_file() and sat_path.is_file()):
            out["missing"].append(t)
            continue
        host, sat = read_ppm(host_path), read_ppm(sat_path)
        out["mismatched"][str(t)] = compare(host, sat, PICTURE_OFFSET)
        if sample is None:
            sample = (host, sat)
    whys = []
    if out["missing"]:
        whys.append(f"no picture pair for ticks {out['missing']}")
    off = {t: n for t, n in out["mismatched"].items() if n}
    if off:
        whys.append(f"pixels differ: {off}")
    out["failure_case_rejected"] = False
    if sample is not None:
        host, (w, h, rgb) = sample
        x, y = PICTURE_FAILURE_PIXEL
        i = 3 * ((y + PICTURE_OFFSET[1]) * w + x + PICTURE_OFFSET[0])
        stale = bytearray(rgb)
        stale[i] ^= 0xF8
        out["failure_case_rejected"] = (
            compare(host, (w, h, bytes(stale)), PICTURE_OFFSET) > 0
        )
    out["pass"] = not whys and out["failure_case_rejected"]
    if whys:
        out["why"] = "; ".join(whys)
    return out


def gate(
    run_dir: Path,
    work: Path,
    rom: Path,
    candidate: Path | None,
    command: str,
    parity_report: Path | None = None,
    native_report: Path | None = None,
    route_run: Path | None = None,
    pictures: Path | None = None,
    nohold_pictures: Path | None = None,
) -> dict[str, Any]:
    sc = scope(run_dir)
    play = stage1_play(read_ctx(run_dir / "2p.ctx"), read_display(run_dir / "2p.ctx"))
    run = read_route_run(route_run / "summary.txt") if route_run is not None else None
    # The Saturn's timeline figures cover its frame ring: the run's last
    # (plots_seen) frames.
    genesis = None
    if run is not None and run["route_ticks"] and run["plots_seen"]:
        genesis = genesis_latency(
            run_dir / "2p.pads",
            (run["route_ticks"] - run["plots_seen"], run["route_ticks"]),
        )
    join = p2_join(work, rom, candidate)
    lifted = lifted_entries()
    routines = json.loads((run_dir / "sor2_manifest.json").read_text())["routines"]
    first = slice_first(run_dir)
    all_entries = set(slice_scope(routines, first, sc["stage1_ticks"][1])["entry_set"])
    # The sound driver stays the cartridge's (sor2_sound_request); points
    # inside other code are covered by lifting that code, unless another
    # routine's indirect jump reaches them.
    dispatched = run_dispatch(run_dir, routines)
    inner = inner_entries(routines, dispatched)
    slice_set = {e for e in all_entries if e < SOUND_BASE} - inner
    clauses = {
        "slice_lifted": {
            "pass": True if slice_set <= lifted else None,
            "lifted_in_slice": len(slice_set & lifted),
            "slice_entries": len(slice_set),
            "inner_entries": len(all_entries & inner),
            "dispatch_targets_kept": len(all_entries & dispatched),
            "sound_driver_entries": len({e for e in all_entries if e >= SOUND_BASE}),
        },
        "stage1_2p_60fps_stock_2mib": fps_clause(
            run, play, reference_lost=read_native_lost(native_report)
        ),
        "parity_every_lifted_routine": parity_clause(
            lifted, parity_report, native_report, inside_entries()
        ),
        "frame_timeline_measured": timeline_clause(run, genesis),
        "stage1_pictures_match": picture_clause(pictures),
        "cold_code_not_hot": cold_code_clause(
            [int(h["entry"][1:], 16) for h in sc["stage1_work"]["hot_99"]]
        ),
        "deaths_game_over_to_title": nohold_clause(
            read_ctx(run_dir / "nohold.ctx"), native_report, nohold_pictures
        ),
        "p2_object_agrees_at_join_tick": {
            "pass": join["candidate_agrees"],
            "check_sound": join["check_sound"],
            "failure_case_rejected": join["failure_case_rejected"],
        },
    }
    passed = all(c["pass"] is True for c in clauses.values())
    return {
        "command": command,
        "scope": sc,
        "p2_join": join,
        "route_run": run,
        "clauses": clauses,
        "gate_pass": passed,
    }


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("scope")
    s.add_argument("run_dir", type=Path)
    j = sub.add_parser("p2-join")
    j.add_argument("work", type=Path)
    j.add_argument("--candidate", type=Path)
    j.add_argument("--rom", type=Path, default=ROM)
    g = sub.add_parser("gate")
    g.add_argument("run_dir", type=Path)
    g.add_argument("work", type=Path)
    g.add_argument("out", type=Path)
    g.add_argument("--candidate", type=Path)
    g.add_argument("--rom", type=Path, default=ROM)
    g.add_argument("--parity", type=Path)
    g.add_argument("--native-run", type=Path)
    g.add_argument("--route-run", type=Path)
    g.add_argument("--pictures", type=Path)
    g.add_argument("--nohold-pictures", type=Path)
    g.add_argument("--command", default="")
    n = sub.add_parser("nohold-script")
    n.add_argument("out", type=Path)
    q = sub.add_parser("queue")
    q.add_argument("run_dir", type=Path)
    q.add_argument("out", type=Path)
    args = ap.parse_args(argv)
    if args.cmd == "queue":
        rows = queue(args.run_dir)
        cols = ["entry", "per_tick", "under", "kind", "group", "callees", "callers"]
        lines = ["rank\t" + "\t".join(cols)]
        for i, r in enumerate(rows, 1):
            lines.append(
                f"{i}\t${r['entry']:06X}\t" + "\t".join(str(r[c]) for c in cols[1:])
            )
        args.out.write_text("\n".join(lines) + "\n")
        print(f"queue: {len(rows)} entries to lift")
        return 0
    if args.cmd == "nohold-script":
        args.out.write_text(nohold_script(ROUTE.read_text()))
        return 0
    if args.cmd == "scope":
        json.dump(scope(args.run_dir), sys.stdout, indent=1)
        print()
        return 0
    if args.cmd == "p2-join":
        r = p2_join(args.work, args.rom, args.candidate)
        json.dump(r, sys.stdout, indent=1)
        print()
        return (
            0
            if r["check_sound"] and r["failure_case_rejected"] and r["candidate_agrees"]
            else 1
        )
    report = gate(
        args.run_dir,
        args.work,
        args.rom,
        args.candidate,
        args.command,
        args.parity,
        args.native_run,
        args.route_run,
        args.pictures,
        args.nohold_pictures,
    )
    args.out.write_text(json.dumps(report, indent=1) + "\n")
    sc, hot = report["scope"]["slice"], report["scope"]["stage1_work"]
    print(
        f"slice: {sc['entries']} entries ({sc['game_entries']} game, "
        f"{sc['sound_driver_entries']} sound driver), "
        f"{sc['instruction_starts_executed']} "
        f"instruction starts run; {sc['seed_entries_in_slice']} seeded, "
        f"{sc['to_lift_beyond_seeds']} to lift"
    )
    print(
        f"stage 1 work: {hot['non_idle_instructions_per_tick_mean']} insns/tick; "
        f"entries for share {hot['entries_for_share']}; "
        f"seeds own {hot['seed_share']:.1%}, "
        f"sound driver {hot['sound_driver_share']:.1%}"
    )
    for name, c in report["clauses"].items():
        state = {True: "PASS", False: "FAIL", None: "OPEN"}[c["pass"]]
        rest = {k: v for k, v in c.items() if k not in ("pass", "report")}
        print(f"{name}: {state} {json.dumps(rest)}")
    print("gate:", "PASS" if report["gate_pass"] else "not passed")
    return 0 if report["gate_pass"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
