"""M4.2 lift queue for Streets of Rage 3: three editions, one queue.

    ./invenv.sh python -m tools.decomp.sor3_m42 RUN_DIR

RUN_DIR is ``tools/decomp/sor3_m42.sh``'s output; no new trace is needed to make the
queue again. Writes RUN_DIR/never-ran-triage.tsv and RUN_DIR/lift-queue.tsv.

**What is lifted.** An entry of a manifest that some code reaches: from the vectors on,
through calls, tables, code that runs on into it, addresses that code takes (``LEA``,
``PEA``) and the jumps that the routes took. The rest is class ``b``. What is only a
point inside other code (``sor2_m22b.inner_entries``) is ``i`` and lifted with it. What
is reached and no route ran is ``e`` and lifted. The sound driver is ``M4.3``'s.

**Rows.** One for a routine of the USA (Europe has the same at the same addresses), with
Japan's partner (``editions.Alignment``, here without the dead code), and one for a
routine that Japan alone has, ``JP $......``. An instruction counts for the nearest
entry at or before it. ``insns`` counts the USA's, or Japan's in its own rows;
``jp_new`` Japan's in a partner that have none like them in the USA; ``unrun`` how many
of ``insns`` no route ran.

**Order.** Callees and the owners of shared code first, of both editions together. Waves
and batches as ``sor1_m32.batches`` cuts them, by address within a wave: a batch is one
stretch of the program. The unpackers are one group (the packs hold their output).
"""

from __future__ import annotations

import argparse
import json
import sys
from collections import Counter, defaultdict
from collections.abc import Callable, Iterable, Mapping, Sequence
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

from tools.decomp.callgraph import Graph
from tools.decomp.editions import Alignment, Program, Shape, blocks
from tools.decomp.sor1_m32 import batches
from tools.decomp.sor2_m22b import (
    dispatch_targets,
    inner_entries,
    owners,
)
from tools.decomp.sor2_m22c import order_queue, tail_edges
from tools.decomp.verify_coverage import scan_tags

REPO = Path(__file__).resolve().parents[2]
INPUTS = REPO / "local" / "inputs"
ROMS = {
    "us": "streets-of-rage-3-usa.md",
    "jp": "bare-knuckle-3-japan.md",
    "eu": "streets-of-rage-3-europe.md",
}
SOUND_BASE = 0x1A8000
JAPAN = 0x1000000  # added to an address of Japan's cartridge, in keys of rows
BATCH = 450
MARKS = (5_000, 10_000, 20_000)  # lifted instructions; then the end of each wave
ROUTES = (  # the first route that runs an entry orders it among those ready at once
    "us-2p",
    "us-1p-axel",
    "us-1p-roo",
    "us-1p-skate",
    "us-shiva",
    "us-battle",
    "us-attract",
    "us-options",
    "us-join",
    "jp-2p",
    "jp-1p-axel",
    "jp-1p-roo",
    "jp-1p-sammy",
    "jp-ash-shiva",
    "jp-battle",
    "jp-attract",
    "jp-options",
    "jp-join",
    "eu-2p",
    "eu-1p-axel",
    "eu-late",
    "eu-attract",
)
UNPACKERS = (0x001290, 0x001940)  # Nemesis and Enigma, with the lists' two routines
UNPACK_LISTS = (0x030E42, 0x030E5C)
NEVER = (99, "-", 0, "")
MIN_ALIKE = 0.5  # of the instructions, for a routine of SoR2 to be named
MIN_INSNS = 8  # shorter ones are alike by chance
AREAS = (  # names for files, by the USA's addresses
    (0x000000, "sys"),
    (0x002700, "flow"),
    (0x007E00, "player"),
    (0x011000, "obj"),
    (0x013400, "menu"),
    (0x014000, "foe"),
    (0x031200, "stage"),
    (0x046000, "screen"),
)


@dataclass
class Edition:
    name: str
    graph: Graph
    manifest: dict[str, Any]
    first: dict[int, tuple[int, str, int, str]] = field(default_factory=dict)
    play: Counter[int] = field(default_factory=Counter)  # frames of play it ran in
    frames: int = 0  # frames of play of its routes
    jumps: set[tuple[int, int]] = field(default_factory=set)
    pushed: set[int] = field(default_factory=set)
    skips: set[int] = field(default_factory=set)
    waits: set[int] = field(default_factory=set)
    # entry -> {entry it leads to: how}
    edges: dict[int, dict[int, str]] = field(default_factory=dict)
    named: list[tuple[int, int]] = field(default_factory=list)
    reached: set[int] = field(default_factory=set)
    inner: set[int] = field(default_factory=set)

    @property
    def lift(self) -> set[int]:
        return {e for e in self.reached - self.inner if e < SOUND_BASE}

    def read(self, folder: Path) -> None:
        """The routes' traces (tools/decomp/sor3_trace.c says what the lines are)."""
        for rank, route in enumerate(ROUTES):
            if not route.startswith(self.name):
                continue
            for line in (folder / f"{route}.trace").read_text().splitlines():
                kind, *f = line.split()
                at = 0 if kind == "P" else int(f[0], 16)
                if kind == "I":
                    self.first.setdefault(at, (rank, route, int(f[1]), ""))
                    self.play[at] += int(f[2])
                elif kind == "J":
                    self.jumps.add((at, int(f[1], 16)))
                elif kind == "R" and not after_call(self.graph.data, at):
                    self.pushed.add(at)
                elif kind == "S":
                    self.skips.add(at)
                elif kind == "Y":
                    self.waits.add(at)
                elif kind == "P":
                    self.frames += int(f[0])


def after_call(rom: bytes, at: int) -> bool:
    """A JSR or BSR of any length ends at ``at``."""
    ops = [(n, int.from_bytes(rom[at - n : at - n + 2], "big")) for n in (2, 4, 6)]
    return any(op & 0xFFC0 == 0x4E80 or op >> 8 == 0x61 for _, op in ops)


def link(
    manifest: Mapping[str, Any],
    jumps: Iterable[tuple[int, int]] = (),
    named: Iterable[tuple[int, int]] = (),
    own: Mapping[int, set[int]] | None = None,
) -> dict[int, dict[int, str]]:
    """Entry -> the entries it leads to, each with how. ``jumps`` are (target, site) of
    the routes, ``named`` (entry, site) of the addresses that code takes. ``own``: the
    entries that a site counts for, by default every one whose code holds it."""
    if own is None:
        own = owners(manifest["routines"])
    starts = {int(r["start"], 16) for r in manifest["routines"]}
    out: dict[int, dict[int, str]] = {e: {} for e in starts}

    def add(site: int, to: int, how: str) -> None:
        if to in starts:
            for e in own.get(site, ()):
                if e != to:
                    out[e].setdefault(to, how)

    for r in manifest["routines"]:
        for site in r["callers"]:
            add(int(site, 16), int(r["start"], 16), f"called at ${site}")
    for t in manifest["tables"]:
        for site in t["sites"]:
            for to in t["entries"]:
                add(int(site, 16), int(to, 16), f"in table ${t['base']}")
    for to, site in named:
        add(site, to, f"named at ${site:06X}")
    for to, site in sorted(jumps):
        add(site, to, f"jumped to at ${site:06X}")
    for pc in own.keys() & starts:
        add(pc, pc, "runs on into it")
    return out


def closure(
    edges: Mapping[int, Mapping[int, str]], roots: Iterable[int]
) -> dict[int, int | None]:
    """Every entry that the roots lead to, with the one before it on a shortest way: the
    last in the cartridge, where several hold the same code."""
    came: dict[int, int | None] = dict.fromkeys(sorted(roots, reverse=True))
    todo = list(came)
    for e in todo:  # grows
        for to in sorted(edges[e]):
            if to not in came:
                came[to] = e
                todo.append(to)
    return came


def taken(graph: Graph) -> list[tuple[int, int]]:
    """(entry, site): the entries whose address a LEA or PEA of the code takes."""
    out = []
    for pc in graph.code:
        op = int.from_bytes(graph.data[pc : pc + 2], "big")
        insn = graph.decode(pc)
        if insn and (op in (0x4879, 0x487A) or op & 0xF1FF in (0x41FA, 0x41F9)):
            out += [(a, pc) for _, a in insn.addresses if a in graph.routines]
    return out


def edition(name: str, run_dir: Path) -> Edition:
    path = run_dir / name / f"sor3_manifest_{name}.json"
    manifest = json.loads(path.read_text())
    graph = Graph((INPUTS / ROMS[name]).read_bytes(), "sor3")
    routines = manifest["routines"]
    graph.build([int(r["start"], 16) for r in routines if r["how"] == "extra"])
    if json.loads(json.dumps(graph.manifest())) != manifest:
        raise SystemExit(f"{path} is not what callgraph.py makes now")
    ed = Edition(name, graph, manifest)
    ed.read(run_dir / name)
    ed.named = taken(graph)
    ed.edges = link(ed.manifest, ed.jumps, ed.named)
    vectors = [int(r["start"], 16) for r in routines if r["how"] == "vector"]
    ed.reached = set(closure(ed.edges, vectors))
    ed.inner = inner_entries(routines, dispatch_targets(routines, ed.jumps))
    own = owners(routines)
    if lost := {pc for pc in ed.first if not own.get(pc, set()) & ed.reached}:
        raise SystemExit(f"{name}: ran, but not reached: {sorted(map(hex, lost))}")
    return ed


def triage(ed: Edition) -> list[tuple[int, str, str, str, str]]:
    """(entry, class, reason, callers, how) of each entry that no route ran."""
    ran = {e for e in ed.edges if e in ed.first}
    came = closure(ed.edges, ran)
    own = owners(ed.manifest["routines"])
    back: dict[int, list[int]] = defaultdict(list)
    for e, tos in ed.edges.items():
        for to in tos:
            back[to].append(e)
    out = []
    for r in ed.manifest["routines"]:
        e = int(r["start"], 16)
        if e in ed.first:
            continue
        callers = " ".join(f"${c}" for c in r["callers"][:4]) or "-"
        if e >= SOUND_BASE:
            row = ("s", "in the sound driver")
        elif e not in ed.reached:
            if back[e]:
                why = f"only ${min(back[e]):06X} leads here, which nothing reaches"
            elif ed.graph.data[e : e + 2] == b"\x4e\x71":
                why = "the NOP between a jump and its table of branches"
            else:
                why = "no code, table or taken address leads here"
            row = ("b", why)
        elif e in ed.inner:
            holder = max((x for x in own[e] if x < e), default=min(own[e] - {e}))
            row = ("i", f"a point inside ${holder:06X}'s code: lifted with it")
        else:
            way, x = [], e
            while (p := came.get(x)) is not None:
                way.append(p)
                x = p
            if not way:
                row = ("e", "a vector: runs only on a fault or an interrupt not in use")
            else:
                why = f"{ed.edges[way[0]][e]}, in ${way[0]:06X}"
                if len(way) > 1:
                    why += f"; {len(way)} steps from ${way[-1]:06X}, which ran"
                row = ("e", why)
        out.append((e, *row, callers, r["how"]))
    return out


def reduced(ed: Edition) -> Program:
    """The edition's program with only the entries to lift. Some of them jump into the
    sound driver: its instructions are left out."""
    ed.graph.routines = {e: ed.graph.routines[e] for e in sorted(ed.lift)}
    for r in ed.graph.routines.values():
        r.insns = {pc for pc in r.insns if pc < SOUND_BASE}
    return Program(ed.name, ed.graph.data, "sor3", ed.graph)


def sor2_lifted() -> tuple[Program, dict[int, str]]:
    """SoR2's program, only the entries that src/sor2 lifts, and each one's file."""
    rom = (INPUTS / "streets-of-rage-2-usa.md").read_bytes()
    graph = Graph(rom, "sor2")
    graph.build()
    tags = scan_tags([REPO / "src" / "sor2" / "game"])
    files = {
        e: Path(f).name
        for e, found in tags.items()
        for kind, f in found
        if kind == "routine" and e in graph.routines
    }
    graph.routines = {e: r for e, r in graph.routines.items() if e in files}
    return Program("sor2", rom, "sor2", graph), files


def closest(
    want: Mapping[int, Sequence[Any]], have: Mapping[int, Sequence[Any]]
) -> dict[int, tuple[float, int]]:
    """For each routine (its instructions' shapes) the routine of ``have`` with the
    largest share of equal shapes in the same order, if at least MIN_ALIKE of both."""
    bags = {y: Counter(q) for y, q in have.items() if len(q) >= MIN_INSNS}
    out: dict[int, tuple[float, int]] = {}
    for x, p in want.items():
        if len(p) < MIN_INSNS:
            continue
        bag = Counter(p)
        best = (MIN_ALIKE, -1)
        bounds = sorted(
            (
                (2 * (bag & other).total() / (len(p) + len(have[y])), y)
                for y, other in bags.items()
            ),
            reverse=True,
        )
        for bound, y in bounds:
            if bound < best[0]:
                break  # the order can only lower the share
            share = 2 * sum(n for *_, n in blocks(p, have[y])) / (len(p) + len(have[y]))
            best = max(best, (share, y))
        if best[1] >= 0:
            out[x] = best
    return out


def busiest(ed: Edition, program: Program, at: int) -> float:
    """Of the frames of play, the percentage in which the routine's most frequent
    instruction ran (a loop's entry runs only once)."""
    return 100 * max(ed.play[pc] for pc in program.own[at]) / ed.frames


def area(at: int) -> str:
    return next(name for base, name in reversed(AREAS) if at >= base)


Edges = dict[int, set[int]]


def paired(
    us: Edition, jp: Edition, eu: Edition, both: Alignment, europe: Alignment
) -> dict[int, dict[str, Any]]:
    """The rows by key, with what the comparison of the editions says."""
    differs = {r["a"]: r["class"] for r in europe.rows() if "a" in r}
    out: dict[int, dict[str, Any]] = {}
    for r in both.rows():
        y: int | None = r.get("b")
        row: dict[str, Any] = {"jp": y, "class": r["class"], "eu": "-", "jp_new": 0}
        if "a" in r:
            x: int = r["a"]
            own, ran = both.a.own[x], us.first.keys() | eu.first.keys()
            row["eu"] = differs[x]
            if y is not None:
                row["jp_new"] = len(both.b.own[y]) - len(both.matches(x, y))
        else:
            x = JAPAN + r["b"]
            own, ran = both.b.own[r["b"]], set(jp.first)
        row["insns"], row["unrun"] = len(own), sum(pc not in ran for pc in own)
        out[x] = row
    return out


def needs_of(
    ed: Edition, program: Program, key: Callable[[int], int], within: set[int]
) -> tuple[Edges, Edges]:
    """What the entries of one edition call or take the address of, and whose code they
    run on into, in keys of rows."""
    # A jump to a vector starts the game anew: its caller needs nothing of it.
    vectors = {
        int(r["start"], 16) for r in ed.manifest["routines"] if r["how"] == "vector"
    }
    # A call counts for the code's owner; who runs on into it has that in the tails.
    own = {pc: {e} for pc, e in program.owner.items()}
    calls = link(ed.manifest, ed.jumps, ed.named, own)
    tails = tail_edges(ed.manifest["routines"], ed.lift)
    out: tuple[Edges, Edges] = ({}, {})
    for e in ed.lift:
        a = key(e)
        if a in within:
            for edges, tos in zip(out, (set(calls[e]), tails[e]), strict=True):
                edges[a] = {key(to) for to in tos - vectors} & within - {a}
    return out


def queue(
    us: Edition, jp: Edition, eu: Edition
) -> tuple[list[dict[str, Any]], dict[str, int]]:
    if (us.lift, us.inner) != (eu.lift, eu.inner):
        raise SystemExit("Europe's entries to lift are not the USA's")
    programs = {e.name: reduced(e) for e in (us, jp, eu)}
    both = Alignment(programs["us"], programs["jp"])
    rows = paired(us, jp, eu, both, Alignment(programs["us"], programs["eu"]))
    within = set(rows)  # an entry without an instruction of its own has no row
    partner = {y: x for x, y in both.pairs.items()}

    edges: Edges = {e: set() for e in within}
    tails: Edges = {e: set() for e in within}
    runs = dict.fromkeys(within, NEVER)
    notes: dict[int, set[str]] = defaultdict(set)
    for ed in (us, jp, eu):

        def key(e: int, japan: bool = ed is jp) -> int:
            return partner.get(e, JAPAN + e) if japan else e

        for all_, some in zip(
            (edges, tails), needs_of(ed, programs[ed.name], key, within), strict=True
        ):
            for e, tos in some.items():
                all_[e] |= tos
        for e in ed.lift:
            if (a := key(e)) in within:
                runs[a] = min(runs[a], ed.first.get(e, NEVER))
                sets = {"waits": ed.waits, "skips": ed.skips, "pushed": ed.pushed}
                notes[a] |= {note for note, found in sets.items() if e in found}
    low, high = UNPACKERS
    ring = sorted({e for e in within if low <= e < high} | {*UNPACK_LISTS})
    order = {e: set(tos) for e, tos in edges.items()}
    for one, other in zip(ring, ring[1:] + ring[:1], strict=True):
        order[one].add(other)  # in a ring they are one group, so one batch
        notes[one].add("unpacker")

    place, last = {x: x for x in programs["us"].starts}, 0
    for y in programs["jp"].starts:  # Japan's own: after the partner before it
        last = partner.get(y, last)
        place[JAPAN + y] = last
    size = {e: r["insns"] + r["jp_new"] for e, r in rows.items()}
    out = batches(
        order_queue(order, set(), runs, tails),
        {e: order[e] | tails[e] for e in within},
        size,
        BATCH,
        place.__getitem__,
    )

    def shapes(program: Program, starts: Iterable[int]) -> dict[int, list[Shape]]:
        return {s: [program.tokens[pc].shape for pc in program.own[s]] for s in starts}

    sor2, files = sor2_lifted()
    want = shapes(both.a, both.a.starts)
    own = shapes(both.b, [e - JAPAN for e in within if e >= JAPAN])
    want |= {JAPAN + y: s for y, s in own.items()}
    near = closest(want, shapes(sor2, sor2.starts))
    callers: Edges = defaultdict(set)
    for e, tos in edges.items():
        for to in tos:
            callers[to].add(e)
    homes: dict[int, Counter[str]] = defaultdict(Counter)
    for row in out:
        homes[row["batch"]][area(place[row["entry"]])] += size[row["entry"]]
    total, marks = 0, list(MARKS)
    for row, after in zip(out, [*out[1:], {"batch": 0, "wave": 0}], strict=True):
        e = row["entry"]
        row |= rows[e]
        share = 0.0
        if e < JAPAN:
            share = busiest(us, programs["us"], e)
        if row["jp"] is not None:
            share = max(share, busiest(jp, programs["jp"], row["jp"]))
        row["play"] = share
        row["code"] = "?" if row["route"] == "-" else "hot" if share else "cold"
        row["callers"], row["callees"] = sorted(callers[e]), sorted(edges[e])
        row["tails"], row["notes"] = sorted(tails[e]), sorted(notes[e])
        row["alike"], row["sor2"] = near.get(e, (0.0, None))
        row["sor2_file"] = files.get(row["sor2"], "-")
        home = homes[row["batch"]].most_common(1)[0][0]
        end = "" if row["code"] == "hot" else "_cold"
        row["file"] = f"sor3_{home}_b{row['batch']:03}{end}.c"
        total += size[e]
        row["total"], row["gate"] = total, "-"
        if after["batch"] != row["batch"]:
            if marks and total >= marks[0]:
                row["gate"] = str(marks.pop(0))
            elif not marks and after["wave"] != row["wave"]:
                row["gate"] = f"wave {row['wave']}"
    return out, {
        "rows": len(out),
        "insns": sum(r["insns"] for r in out if r["entry"] < JAPAN),
        "japan's own rows": sum(r["insns"] for r in out if r["entry"] >= JAPAN),
        "japan's in partners": sum(r["jp_new"] for r in out),
        "ran on no route": sum(r["unrun"] for r in out),
        "waves": max(r["wave"] for r in out),
        "batches": max(r["batch"] for r in out),
    }


COLUMNS = (
    "jp",
    "class",
    "eu",
    "insns",
    "jp_new",
    "unrun",
    "wave",
    "batch",
    "file",
    "total",
    "gate",
    "code",
    "play",
    "route",
    "sor2",
    "alike",
    "sor2_file",
    "notes",
    "callers",
    "callees",
    "tails",
)


def address(e: int) -> str:
    return f"${e:06X}" if e < JAPAN else f"JP ${e - JAPAN:06X}"


def cell(name: str, value: Any) -> str:
    if value is None or value == []:
        return "-"
    if name in ("callers", "callees", "tails"):
        shown = value[:12] if name == "callers" else value
        text = ", ".join(address(e) for e in shown)
        return text + (f", +{len(value) - 12}" if len(shown) < len(value) else "")
    if name in ("jp", "sor2"):
        return address(value)
    if name == "notes":
        return " ".join(value)
    if name == "alike":
        return f"{100 * value:.0f}" if value else "-"
    if name == "play":
        return f"{value:.0f}" if value >= 1 else "<1" if value else "0"
    return str(value)


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    ap.add_argument("run_dir", type=Path)
    args = ap.parse_args(argv)
    us, jp, eu = (edition(name, args.run_dir) for name in ROMS)
    lines = ["entry\tclass\treason\tcallers\thow"]
    for ed in (us, jp):
        found = triage(ed)
        print(ed.name, "never ran:", dict(Counter(r[1] for r in found)))
        tag = "JP " if ed is jp else ""
        lines += ["\t".join((f"{tag}${e:06X}", *rest)) for e, *rest in found]
    (args.run_dir / "never-ran-triage.tsv").write_text("\n".join(lines) + "\n")
    rows, summary = queue(us, jp, eu)
    lines = ["entry\t" + "\t".join(COLUMNS)]
    lines += [
        "\t".join((address(r["entry"]), *(cell(c, r[c]) for c in COLUMNS)))
        for r in rows
    ]
    (args.run_dir / "lift-queue.tsv").write_text("\n".join(lines) + "\n")
    print("queue: " + ", ".join(f"{k} {v}" for k, v in summary.items()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
