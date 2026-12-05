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
                                           [--native-run FILE] [--command C]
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
the join script (which must stay in Stage 1).

Player 2's object is the 256 bytes at $FFF000 (player 1's is at $FFEF00;
both are the slots ``md_sor2_hold_life`` scans). On the join tick of
``tests/parity/scripts/sor2_p2_join.txt`` (2161) the reference's slot
already differs from the idle script's (``$FFF001``, ``$FFF03B``), so the
clause can fail on that tick.
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from collections.abc import Iterable, Mapping, Sequence
from pathlib import Path

from tools.decomp.batches import SOUND_BASE, IN_GAME, read_ctx, routine_insns
from tools.saturn.pad_script import Line, parse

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
    return [(0xFF0000 + i, reference[i], candidate[i]) for i in range(lo, hi)
            if reference[i] != candidate[i]]


def mdrt_wram(mdrt: Path, rom: Path, script_text: str, work: Path, name: str) -> bytes:
    """Work RAM after running ``script_text`` on the lag-free reference."""
    script = work / f"{name}.txt"
    script.write_text(script_text)
    image = work / f"{name}.wram"
    run_dir = work / f"run-{name}"
    subprocess.run(["rm", "-rf", str(run_dir)], check=True)
    proc = subprocess.run([str(mdrt), "--no-ppm", "--lag-free", "--timing", "exact",
                           "--wram-final", str(image), "--script", str(script),
                           "ntsc-u", str(rom), str(run_dir)], capture_output=True, text=True)
    subprocess.run(["rm", "-rf", str(run_dir)], check=True)
    if proc.returncode != 0:
        raise RuntimeError(f"run_mdrt failed: {proc.stderr.strip()}")
    return image.read_bytes()


def p2_join(work: Path, rom: Path, candidate: Path | None) -> dict:
    """The clause on the reference, its failure case, and a candidate if given."""
    mdrt = work / "run_mdrt_ref"
    join = parse((SCRIPTS / "sor2_p2_join.txt").read_text())
    idle = parse((SCRIPTS / "sor2_p2_idle.txt").read_text())
    ref = mdrt_wram(mdrt, rom, cut_script(join, JOIN_TICK), work, "join")
    again = mdrt_wram(mdrt, rom, cut_script(join, JOIN_TICK), work, "join-again")
    idle_img = mdrt_wram(mdrt, rom, cut_script(idle, JOIN_TICK), work, "idle")
    stripped = mdrt_wram(mdrt, rom, cut_script(join, JOIN_TICK, strip_p2=True), work, "join-p1only")
    before = mdrt_wram(mdrt, rom, cut_script(join, JOIN_TICK - 1), work, "join-before")
    before_idle = mdrt_wram(mdrt, rom, cut_script(idle, JOIN_TICK - 1), work, "idle-before")

    def fmt(diff: Iterable[tuple[int, int, int]]) -> list[str]:
        return [f"${a:06X} {r:02X}/{c:02X}" for a, r, c in diff]

    result: dict = {
        "join_tick": JOIN_TICK,
        "p2_object": f"${0xFF0000 + P2_OBJECT[0]:06X}-${0xFF0000 + P2_OBJECT[1] - 1:06X}",
        "join_vs_idle_at_join_tick": fmt(p2_object_diff(ref, idle_img)),
        "join_vs_idle_tick_before": fmt(p2_object_diff(before, before_idle)),
        "reference_repeat": fmt(p2_object_diff(ref, again)),
        "failure_case_port1_only": fmt(p2_object_diff(ref, stripped)),
    }
    # The clause has teeth on this tick, the reference is deterministic, and
    # a candidate that ignores port 2 is rejected.
    result["check_sound"] = (bool(result["join_vs_idle_at_join_tick"])
                             and not result["join_vs_idle_tick_before"]
                             and not result["reference_repeat"])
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
    return {int(m.group(1), 16) for f in seed_dir.glob("sor2_0*.c")
            if (m := re.fullmatch(r"sor2_([0-9a-f]{6})\.c", f.name))}


def lifted_entries(game_dir: Path = GAME_SRC) -> set[int]:
    """Entries tagged ``@routine $XXXXXX`` in src/sor2/game/ (none until lifted),
    and ``@inside $XXXXXX``: an entry lifted inside a tagged routine and
    checked through that routine's spec (one that returns to its caller's
    caller, or a shared tail), so it has no spec of its own."""
    out: set[int] = set()
    if game_dir.is_dir():
        for f in game_dir.rglob("*.c"):
            out |= {int(h, 16) for h in re.findall(r"@(?:routine|inside) \$([0-9A-Fa-f]{6})", f.read_text())}
    return out


def slice_scope(routines: Sequence[dict], first: Mapping[int, int], end_tick: int) -> dict:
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


ENTRY_HOWS = ("call", "vector")  # entries the 68000 code calls or vectors to


def read_targets(path: Path) -> list[tuple[int, int]]:
    """(target, source) pairs of tools/decomp/pc_targets.c's output."""
    out = []
    for line in path.read_text().splitlines():
        target, source, _ = line.split()
        out.append((int(target, 16), int(source, 16)))
    return out


def owners(routines: Sequence[dict]) -> dict[int, set[int]]:
    """Each decoded instruction's entries."""
    out: dict[int, set[int]] = {}
    for r in routines:
        start = int(r["start"], 16)
        for pc in routine_insns(r):
            out.setdefault(pc, set()).add(start)
    return out


def dispatch_targets(routines: Sequence[dict], pairs: Iterable[tuple[int, int]]) -> set[int]:
    """Targets of a run's indirect JMP or JSR made from other code: no entry
    holds both the jump and its target. A jump table inside one routine
    is lifted with it; a target reached from another routine (a mode
    table read by the main loop) needs a C function of its own."""
    own = owners(routines)
    return {t for t, s in pairs if not own.get(s, set()) & own.get(t, set())}


def inner_entries(routines: Sequence[dict], dispatched: Iterable[int] = ()) -> set[int]:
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
        if any(s != start and (called or s < start) for s, called in owner.get(start, ())):
            out.add(start)
    return out


def hot_set(routines: Sequence[dict], counts: Mapping[int, int], ticks: int,
            seeds: set[int]) -> dict:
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
        "sound_driver_share": round(sum(n for e, n in per.items() if e >= SOUND_BASE) / total, 4),
        "hot_99": [{"entry": f"${e:06X}", "per_tick": round(n / ticks, 1), "seed": e in seeds}
                   for e, n in ranked[:n99]],
    }


def scope(run_dir: Path) -> dict:
    routines = json.loads((run_dir / "sor2_manifest.json").read_text())["routines"]
    ctx = read_ctx(run_dir / "2p.ctx")
    start, end = stage1_window(ctx)
    first = read_first(run_dir / "2p.first")
    join_ctx = read_ctx(run_dir / "join.ctx")
    if any(mode == IN_GAME and stage > 0 for mode, stage, _ in join_ctx.values()):
        raise ValueError("the join script leaves Stage 1")
    for pc in read_first(run_dir / "join.first"):
        first[pc] = min(first.get(pc, 0), 0)  # in the slice
    seeds = seed_entries()
    sc = slice_scope(routines, first, end)
    entry_set = set(sc.pop("entry_set"))
    sc["seed_entries_in_slice"] = len(seeds & entry_set)
    sc["to_lift_beyond_seeds"] = len(entry_set - seeds)
    hot = hot_set(routines, read_counts(run_dir / "stage1.counts"), end - start, seeds)
    return {"stage1_ticks": [start, end], "manifest_entries": len(routines),
            "slice": sc, "stage1_work": hot}


def call_edges(manifest: Mapping, within: set[int]) -> dict[int, set[int]]:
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


def lift_queue(edges: Mapping[int, set[int]], per_tick: Mapping[int, float], done: set[int],
               seeds: set[int]) -> list[dict]:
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
    # Tarjan's strongly connected components, iterative.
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
        deps = {comp[c] for e in members for c in edges[e]
                if comp[c] != g and not all(m in done for m in groups[comp[c]])}
        pending[g] = len(deps)
        for d in deps:
            group_callers[d].add(g)

    def key(g: int) -> tuple:
        members = groups[g]
        return (members[0] >= SOUND_BASE, -weight[members[0]], -max(per_tick.get(e, 0.0) for e in members),
                members[0])

    heap = [key(g) + (g,) for g in range(len(groups)) if pending[g] == 0]
    heapq.heapify(heap)
    out: list[dict] = []
    while heap:
        *_, g = heapq.heappop(heap)
        for e in groups[g]:
            if e not in done:
                out.append({"entry": e, "per_tick": round(per_tick.get(e, 0.0), 1),
                            "under": round(weight[e], 1),
                            "kind": "sound" if e >= SOUND_BASE else ("seed" if e in seeds else "game"),
                            "group": len(groups[g]),
                            "callees": len(edges[e]), "callers": len(callers[e])})
        for c in group_callers[g]:
            pending[c] -= 1
            if pending[c] == 0:
                heapq.heappush(heap, key(c) + (c,))
    return out


def run_dispatch(run_dir: Path, routines: Sequence[dict]) -> set[int]:
    """Cross-routine indirect targets of the two-player route to Stage 1's
    end and the join script (sor2_m22b.sh writes both)."""
    pairs = read_targets(run_dir / "2p.targets") + read_targets(run_dir / "join.targets")
    return dispatch_targets(routines, pairs)


def queue(run_dir: Path) -> list[dict]:
    manifest = json.loads((run_dir / "sor2_manifest.json").read_text())
    routines = manifest["routines"]
    start, end = stage1_window(read_ctx(run_dir / "2p.ctx"))
    first = read_first(run_dir / "2p.first")
    for pc in read_first(run_dir / "join.first"):
        first[pc] = 0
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
    return lift_queue(edges, per_tick, lifted_entries() | inner_entries(routines, run_dispatch(run_dir, routines)), seeds)


def parity_clause(lifted: set[int], report: Path | None, native_report: Path | None = None) -> dict:
    """The parity clause from tests/parity/sor2_parity.sh's report and the
    whole-game native run's (tests/parity/sor2_native_run.sh), which must
    end "native run: PASS"."""
    if not lifted:
        return {"pass": None, "lifted_entries": 0}
    if report is None or not report.exists():
        return {"pass": False, "lifted_entries": len(lifted), "why": "no parity report"}
    lines = report.read_text().splitlines()
    passing = {int(m.group(1), 16) for line in lines
               if (m := re.match(r"([0-9A-Fa-f]{6}) plain pass:", line))}
    missing = sorted(lifted - passing)
    native = (native_report.read_text().splitlines()
              if native_report is not None and native_report.exists() else [])
    native_ok = bool(native) and native[-1] == "native run: PASS"
    ok = bool(lines) and lines[-1] == "parity: PASS" and not missing and native_ok
    out: dict = {"pass": ok, "lifted_entries": len(lifted), "report": lines, "native_run": native}
    if missing:
        out["missing"] = [f"${e:06X}" for e in missing]
    if not native_ok:
        out["why"] = "the whole-game native run does not pass" if native else "no native run report"
    return out


def gate(run_dir: Path, work: Path, rom: Path, candidate: Path | None, command: str,
         parity_report: Path | None = None, native_report: Path | None = None) -> dict:
    sc = scope(run_dir)
    join = p2_join(work, rom, candidate)
    lifted = lifted_entries()
    routines = json.loads((run_dir / "sor2_manifest.json").read_text())["routines"]
    first = read_first(run_dir / "2p.first")
    for pc in read_first(run_dir / "join.first"):
        first[pc] = 0
    all_entries = set(slice_scope(routines, first, sc["stage1_ticks"][1])["entry_set"])
    # The sound driver stays the cartridge's (sor2_sound_request); points
    # inside other code are covered by lifting that code, unless another
    # routine's indirect jump reaches them.
    dispatched = run_dispatch(run_dir, routines)
    inner = inner_entries(routines, dispatched)
    slice_set = {e for e in all_entries if e < SOUND_BASE} - inner
    clauses = {
        "slice_lifted": {"pass": True if slice_set <= lifted else None,
                         "lifted_in_slice": len(slice_set & lifted), "slice_entries": len(slice_set),
                         "inner_entries": len(all_entries & inner),
                         "dispatch_targets_kept": len(all_entries & dispatched),
                         "sound_driver_entries": len({e for e in all_entries if e >= SOUND_BASE})},
        "stage1_2p_60fps_stock_2mib": {"pass": None, "why": "no SOR2.BIN slice candidate exists"},
        "parity_every_lifted_routine": parity_clause(lifted, parity_report, native_report),
        "frame_timeline_measured": {"pass": None, "why": "needs the slice's renderer on sat_video.c"},
        "p2_object_agrees_at_join_tick": {"pass": join["candidate_agrees"],
                                          "check_sound": join["check_sound"],
                                          "failure_case_rejected": join["failure_case_rejected"]},
    }
    passed = all(c["pass"] is True for c in clauses.values())
    return {"command": command, "scope": sc, "p2_join": join, "clauses": clauses,
            "gate_pass": passed}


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
    g.add_argument("--command", default="")
    q = sub.add_parser("queue")
    q.add_argument("run_dir", type=Path)
    q.add_argument("out", type=Path)
    args = ap.parse_args(argv)
    if args.cmd == "queue":
        rows = queue(args.run_dir)
        cols = ["entry", "per_tick", "under", "kind", "group", "callees", "callers"]
        lines = ["rank\t" + "\t".join(cols)]
        for i, r in enumerate(rows, 1):
            lines.append(f"{i}\t${r['entry']:06X}\t" + "\t".join(str(r[c]) for c in cols[1:]))
        args.out.write_text("\n".join(lines) + "\n")
        print(f"queue: {len(rows)} entries to lift")
        return 0
    if args.cmd == "scope":
        json.dump(scope(args.run_dir), sys.stdout, indent=1)
        print()
        return 0
    if args.cmd == "p2-join":
        r = p2_join(args.work, args.rom, args.candidate)
        json.dump(r, sys.stdout, indent=1)
        print()
        return 0 if r["check_sound"] and r["failure_case_rejected"] and r["candidate_agrees"] else 1
    report = gate(args.run_dir, args.work, args.rom, args.candidate, args.command, args.parity,
                  args.native_run)
    args.out.write_text(json.dumps(report, indent=1) + "\n")
    sc, hot = report["scope"]["slice"], report["scope"]["stage1_work"]
    print(f"slice: {sc['entries']} entries ({sc['game_entries']} game, "
          f"{sc['sound_driver_entries']} sound driver), {sc['instruction_starts_executed']} "
          f"instruction starts run; {sc['seed_entries_in_slice']} seeded, "
          f"{sc['to_lift_beyond_seeds']} to lift")
    print(f"stage 1 work: {hot['non_idle_instructions_per_tick_mean']} insns/tick; "
          f"entries for share {hot['entries_for_share']}; seeds own {hot['seed_share']:.1%}, "
          f"sound driver {hot['sound_driver_share']:.1%}")
    for name, c in report["clauses"].items():
        state = {True: "PASS", False: "FAIL", None: "OPEN"}[c["pass"]]
        print(f"{name}: {state} {json.dumps({k: v for k, v in c.items() if k not in ('pass', 'report')})}")
    print("gate:", "PASS" if report["gate_pass"] else "not passed")
    return 0 if report["gate_pass"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
