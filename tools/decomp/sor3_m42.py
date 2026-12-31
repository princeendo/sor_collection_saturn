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
entry at or before it among those whose code reaches it, or if all of these come after
it, for the first of them. ``insns`` counts the USA's, or Japan's in its own rows;
``jp_new`` Japan's in a partner that have none like them in the USA; ``unrun`` how many
of both ran in no edition, themselves or their like in the partner. ``joined``: two
entries of one edition that are one routine in the other are one row.

**Order.** Callees and the owners of shared code first, of both editions together. Waves
and batches as ``sor1_m32.batches`` cuts them, by address within a wave: a batch is one
stretch of the program. The unpackers are one group (the packs hold their output) and
batch 1: the harness needs them.
"""

from __future__ import annotations

import argparse
import json
import sys
from collections import Counter, defaultdict
from collections.abc import Callable, Container, Iterable, Mapping, Sequence
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

from tools.decomp.callgraph import Graph
from tools.decomp.editions import Alignment, Program, Shape, blocks
from tools.decomp.m68k_decode import Insn
from tools.decomp.sor1_m32 import batches
from tools.decomp.sor2_m22b import (
    dispatch_targets,
    inner_entries,
    owners,
    table_pairs,
)
from tools.decomp.sor2_m22c import order_queue, tail_edges
from tools.decomp.sor3_tables import compare, cut
from tools.decomp.stack_walk import Walk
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
UNPACK_NEEDS = (0x030F58, 0x030F5A)  # they set the VDP address for a list
# Two routines jump to a set-up ($031518 / $0327CE) and a frame's work ($031A58 /
# $032D0E) of each of the eight stages, by JMP: far apart, 2,548 and 1,777 instructions
# as one routine. The sixteen are named to callgraph.py, so each is a function.
USA_STAGES = """348FA 35B62 3730C 38B28 3A5DA 3BE68 3F048 41CE8
    34ED8 36284 379E2 39074 3AFF4 3CAD4 3F8E4 42764"""
JP_STAGES = """35BD8 36E48 385F2 39E0E 3B8C0 3D11E 40298 42E44
    361B6 3756A 38CC8 3A35A 3C2AA 3DD8A 40B34 43908"""
EXTRA = {
    "us": USA_STAGES.split(),
    "jp": JP_STAGES.split(),
    "eu": USA_STAGES.split(),
}
# The table of the kinds' handlers, and the jumps that find it by $02211A / $022E92, a
# place inside code: callgraph.py names only the two others. Last, the handlers that it
# does not take as the table's: kind $68, after $66's address of data.
KINDS = {
    "us": (0x022136, (0x01162E, 0x022038, 0x022074), (0x0081CA,)),
    "jp": (0x022EAE, (0x011850, 0x022DA4, 0x022DE0), ()),
    "eu": (0x022136, (0x01162E, 0x022038, 0x022074), (0x0081CA,)),
}
FRAME_WAIT = {"us": 0x0011B8, "jp": 0x002202, "eu": 0x0011B8}
# Jumps through a table of words that callgraph.py reads past its end into code.
PAST_END = {
    "us": (0x01D008, 0x025C36, 0x02D5CC),
    "jp": (0x02689E, 0x02B1E6, 0x02E944),
    "eu": (0x01D008, 0x025C36, 0x02D5CC),
}
# (target, site) of the JMP (A6) that no route took: what the code before loads into A6.
READ_JUMPS = {
    "us": [(to, at) for to in (0x01A2D4, 0x01A2F0) for at in (0x01A412, 0x01A436)]
    + [(0x01CBD2, 0x01CC28)],
    "jp": [(to, at) for to in (0x01B10A, 0x01B126) for at in (0x01B248, 0x01B26C)],
}
READ_JUMPS["eu"] = READ_JUMPS["us"]
# Entries of tables, by the USA's address, that do not lead to the partner of Japan's.
# First two handlers of kinds ($68, $76); then the modes $06 and $38, states $44 and $56
# of the seven lists of the player's states, whose words in Japan lead astray; the rest
# lead to code that one edition alone has, or Japan's table ends before.
OTHER_ENTRIES = """221EA 22206
    00416 0047A
    07F50 07F62 07FB4 07FC6 08018 0802A 0807C 0808E 080E0 080F2 08144 08156 081A8 081BA
    11A88 137BA 13972 13974 1AB26 267F0 267F4 26E90 26EA8 2710A 2710C 2710E 27110 27728
    2772C 27730 27734 27738 2773C 27762 27766 2776A 2776E 27772 27776 27F04 27F08 281FE
    4AA70 4AA72 4AA74 4AA76"""
# Entries that only Japan's tables have. $045374 is no table: a longword by chance.
JAPAN_ENTRIES = """8ED4 8ED6 8EE0 8EE2 8F22 8F24 8F26 8F28 8F2A 8F2C 8F2E 8F30
    10BC2 10BC6 13CB4 13CB6 13F14 13F16 13F18 13F1A 13F1C 13F1E 13F20 13F22 13F24 13F26
    13F28 13F2A 13F2C 296D8 45374"""
NEVER = (99, "-", 0, "")
MIN_ALIKE = 0.5  # of the instructions, for a routine of SoR2 to be named
MIN_JOINED = 0.8  # of a routine's instructions, to make it one with its neighbour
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
    pushed: set[tuple[int, int]] = field(default_factory=set)  # (target, RTS)
    skips: set[int] = field(default_factory=set)
    waits: set[int] = field(default_factory=set)  # entries called
    back: set[int] = field(default_factory=set)  # after a call that waited
    # entry -> {entry it leads to: how}
    edges: dict[int, dict[int, str]] = field(default_factory=dict)
    named: list[tuple[int, int]] = field(default_factory=list)
    reached: set[int] = field(default_factory=set)
    inner: set[int] = field(default_factory=set)
    # entry -> the one before it that it is one routine with, in another edition
    joined: dict[int, int] = field(default_factory=dict)
    walk: Walk = field(init=False)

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
                    self.pushed.add((at, int(f[1], 16)))
                elif kind == "S":
                    self.skips.add(at)
                elif kind == "Y":
                    self.waits.add(at)
                elif kind == "W":
                    self.back.add(at)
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
    the routes, ``named`` (target, site) of the addresses that code takes. One of
    these inside another routine leads to the nearest entry before it. ``own``: the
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

    def routine(site: int, to: int) -> int:
        at = own.get(to, set())
        if to in starts or at & own.get(site, set()):
            return to
        return max((e for e in at if e <= to), default=to)

    for to, site in named:
        add(site, routine(site, to), f"named at ${site:06X}")
    for to, site in sorted(jumps):
        add(site, routine(site, to), f"jumped to at ${site:06X}")
    for pc in own.keys() & starts:
        add(pc, pc, "runs on or jumps into it")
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
    """(target, site): the code whose address a LEA or PEA of the code takes. A base of
    data may lie inside code: that is no target."""
    out = []
    for pc in graph.code:
        op = int.from_bytes(graph.data[pc : pc + 2], "big")
        insn = graph.decode(pc)
        if insn and (op in (0x4879, 0x487A) or op & 0xF1FF in (0x41FA, 0x41F9)):
            out += [
                (a, pc)
                for _, a in insn.addresses
                if a in graph.routines
                or (a in graph.code and graph.names_data(pc, a) in ("", "code"))
            ]
    return out


def left_out(
    rom: bytes, code: Container[int], base: int, entries: Iterable[str]
) -> list[str]:
    """The table's longwords, up to the code after it, that lead to code and are none of
    its ``entries``."""
    out = []
    for at in range(base, len(rom), 4):
        if at in code:
            break
        to = int.from_bytes(rom[at : at + 4], "big")
        if to in code:
            out.append(f"{to:06X}")
    return sorted({*out} - {*entries})


def words_to(rom: bytes, code: Container[int], base: int) -> set[int]:
    """Where the words from ``base`` up to the code after them lead, each a distance
    from itself."""
    out = set()
    for at in range(base, len(rom), 2):
        if at in code:
            break
        out.add(at + int.from_bytes(rom[at : at + 2], "big", signed=True))
    return out


def walked(ed: Edition, vectors: Iterable[int]) -> Walk:
    """How each entry to lift leaves. Every odd way out that a run showed must be among
    those that the walk finds."""
    graph = ed.graph
    targets: dict[int, set[int]] = defaultdict(set)
    for t in ed.manifest["tables"]:
        for site in t["sites"]:
            targets[int(site, 16)] |= {int(e, 16) for e in t["entries"]}
    for site in PAST_END[ed.name]:
        targets[site] &= words_to(graph.data, graph.code, site + 2)
    for to, site in [*ed.jumps, *READ_JUMPS[ed.name]]:
        targets[site].add(to)
    sound = {e for e in graph.routines if e >= SOUND_BASE}

    def start(pc: int) -> Insn | None:
        return graph.decode(pc) if pc in graph.code else None

    walk = Walk(graph.data, start, targets, {*vectors} | sound)
    walk.leaves.update({e: {0} for e in sound})
    walk.run(ed.lift)
    skips = {e for e, over in walk.leaves.items() if over - {0}}
    if lost := (ed.skips - skips) | (ed.pushed - walk.pushed):
        raise SystemExit(f"{ed.name}: ways out that the walk does not know: {lost}")
    return walk


def ways(ed: Edition) -> str:
    """What the walk found, for the record's table."""
    walk = ed.walk
    called = set().union(*walk.calls.values())
    both = {e for e in ed.lift & called if walk.entered[e]}
    full = {e for e in both if any(words for _, (words, _) in walk.entered[e])}
    skips = {e for e in ed.lift if walk.leaves[e] - {0}}

    def names(found: Iterable[int]) -> str:
        return " ".join(f"${e:06X}" for e in sorted(found))

    return (
        f"skips {len(skips)}, no run showed {names(skips - ed.skips)}; "
        f"pushed addresses popped {len(walk.pushed)}, to "
        f"{names({to for to, _ in walk.pushed})}; called and entered by a jump "
        f"{len(both)}, with something on the stack {names(full)}, skips too "
        f"{names(full & skips) or 'none'}; RTS to no address {names(walk.unknown)}"
    )


def edition(name: str, run_dir: Path) -> Edition:
    path = run_dir / name / f"sor3_manifest_{name}.json"
    manifest = json.loads(path.read_text())
    graph = Graph((INPUTS / ROMS[name]).read_bytes(), "sor3")
    routines = manifest["routines"]
    graph.build([int(r["start"], 16) for r in routines if r["how"] == "extra"])
    if json.loads(json.dumps(graph.manifest())) != manifest:
        raise SystemExit(f"{path} is not what callgraph.py makes now")
    base, sites, more = KINDS[name]
    kinds = next(t for t in manifest["tables"] if int(t["base"], 16) == base)
    kinds["sites"] += [f"{s:06X}" for s in sites]
    kinds["entries"] += [f"{e:06X}" for e in more]
    if out := left_out(graph.data, graph.code, base, kinds["entries"]):
        raise SystemExit(f"{name}: handlers of kinds left out: {out}")
    ed = Edition(name, graph, manifest)
    ed.read(run_dir / name)
    ed.named = taken(graph)
    ed.edges = link(ed.manifest, ed.jumps, ed.named)
    vectors = [int(r["start"], 16) for r in routines if r["how"] == "vector"]
    ed.reached = set(closure(ed.edges, vectors))
    jumped = [*ed.jumps, *table_pairs(manifest)]
    ed.inner = inner_entries(routines, dispatch_targets(routines, jumped))
    ed.walk = walked(ed, vectors)
    own = owners(routines)
    held = {(int(e, 16), s) for e in kinds["entries"] for s in sites}
    if cut := {p for p in ed.jumps - held if p[1] in sites}:
        raise SystemExit(f"{name}: kinds in no table: {cut}")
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
    """The edition's program with only the entries to lift, less the joined. Some
    of them jump into the sound driver: its instructions are left out."""
    left = sorted(ed.lift - ed.joined.keys())
    ed.graph.routines = {e: ed.graph.routines[e] for e in left}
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


def neighbours(a: Program, b: Program, pairs: Mapping[int, int]) -> dict[int, int]:
    """Entries of ``a`` to join, each with the one before it that runs on into it: one
    of the two has a partner in ``b``, the other none, and the partner is like at least
    MIN_JOINED of the other's instructions too."""

    def found(starts: Sequence[int], y: int) -> int:
        p = [a.tokens[pc].shape for s in starts for pc in a.own[s]]
        return sum(n for *_, n in blocks(p, [b.tokens[pc].shape for pc in b.own[y]]))

    out: dict[int, int] = {}
    for one in a.starts:
        for after in a.starts:
            if after <= one or after not in a.graph.routines[one].insns:
                continue
            if (one in pairs) == (after in pairs) or {one, after} & (
                out.keys() | set(out.values())
            ):
                continue
            here, more = (one, after) if one in pairs else (after, one)
            y = pairs[here]
            gain = found((one, after), y) - found((here,), y)
            if gain >= MIN_JOINED * len(a.own[more]):
                out[after] = one
    return out


def joined(us: Edition, jp: Edition) -> Alignment:
    """The two programs side by side, with the neighbours joined."""
    while True:
        both = Alignment(reduced(us), reduced(jp))
        back = {y: x for x, y in both.pairs.items()}
        more = neighbours(both.a, both.b, both.pairs), neighbours(both.b, both.a, back)
        if not any(more):
            return both
        us.joined |= more[0]
        jp.joined |= more[1]


def area(at: int) -> str:
    return next(name for base, name in reversed(AREAS) if at >= base)


Edges = dict[int, set[int]]


def paired(
    us: Edition, jp: Edition, eu: Edition, both: Alignment, europe: Alignment
) -> dict[int, dict[str, Any]]:
    """The rows by key, with what the comparison of the editions says, and what ran: an
    instruction that two editions share did if it did in one."""
    differs = {r["a"]: r["class"] for r in europe.rows() if "a" in r}
    out: dict[int, dict[str, Any]] = {}
    for r in both.rows():
        y: int | None = r.get("b")
        row: dict[str, Any] = {"jp": y, "class": r["class"], "eu": "-", "jp_new": 0}
        row["values"] = 0
        if "a" in r:
            x: int = r["a"]
            own = both.a.own[x]
            row["eu"] = differs[x]
            like = dict(both.matches(x, y)) if y is not None else {}
            new = set(both.b.own[y]) - set(like.values()) if y is not None else set()
            if y is not None:
                other = both.differences(x, y)
                row["values"] = len({pc for pc, _, what in other if what == "constant"})
            row["jp_new"] = len(new)
            row["unrun"] = sum(
                pc not in us.first
                and pc not in eu.first
                and like.get(pc, -1) not in jp.first
                for pc in own
            )
        else:
            x, own, new = JAPAN + r["b"], [], set(both.b.own[r["b"]])
        row["unrun"] = row.get("unrun", 0) + sum(pc not in jp.first for pc in new)
        row["insns"] = len(own) or len(new)
        out[x] = row
    return out


def needs_of(
    ed: Edition, program: Program, key: Callable[[int], int], within: set[int]
) -> tuple[Edges, Edges]:
    """What the entries of one edition call or take the address of, and whose code they
    run on into, in keys of rows."""
    # A jump to a vector starts the game anew: its caller needs nothing of it, unless it
    # is a vector itself, which runs on into the other.
    vectors = {
        int(r["start"], 16) for r in ed.manifest["routines"] if r["how"] == "vector"
    }
    # A call counts for the code's owner; who runs on into it has that in the tails.
    own = {pc: {e} for pc, e in program.owner.items()}
    calls = link(ed.manifest, ed.jumps, ed.named, own)
    tails = tail_edges(ed.manifest["routines"], ed.lift)
    out: tuple[Edges, Edges] = (defaultdict(set), defaultdict(set))
    for e in ed.lift:
        a = key(e)
        if a in within:
            for edges, tos in zip(out, (set(calls[e]), tails[e]), strict=True):
                left = tos if e in vectors else tos - vectors
                edges[a] |= {key(to) for to in left} & within - {a}
    return out


def queue(
    us: Edition, jp: Edition, eu: Edition
) -> tuple[list[dict[str, Any]], dict[str, int]]:
    if (us.lift, us.inner) != (eu.lift, eu.inner):
        raise SystemExit("Europe's entries to lift are not the USA's")
    both = joined(us, jp)
    eu.joined = us.joined
    programs = {"us": both.a, "jp": both.b, "eu": reduced(eu)}
    europe = Alignment(programs["us"], programs["eu"])
    rows = paired(us, jp, eu, both, europe)
    cuts: set[int] = set()
    for al, ed_b, known in (
        (both, jp, (OTHER_ENTRIES, JAPAN_ENTRIES)),
        (europe, eu, ("", "")),
    ):
        name = ed_b.name
        entries, more_there = compare(
            al,
            (us.manifest["tables"], ed_b.manifest["tables"]),
            (us.lift, ed_b.lift),
        )
        for at, to in more_there:
            print(f"table entry in {name} alone ${at:06X} ${to:06X}")
        for at, to, there, leads in entries:
            what = f"${leads:06X}" if leads else "no code"
            print(f"table entry ${at:06X} ${to:06X}, {name} ${there:06X} {what}")
        found = [e[0] for e in entries], [e[0] for e in more_there]
        for have, pinned in zip(found, known, strict=True):
            if odd := {*have} ^ {int(x, 16) for x in pinned.split()}:
                raise SystemExit(f"{name}: other entries: {sorted(map(hex, odd))}")
        alike = [r["a"] for r in al.rows() if r["class"] in ("same", "moved")]
        more, ended = cut(al, alike)
        print(f"{name}: tables cut at a name in {ended} rows, {len(more)} differ")
        cuts |= more
    within = set(rows)  # an entry without an instruction of its own has no row
    partner = {y: x for x, y in both.pairs.items()}

    edges: Edges = {e: set() for e in within}
    tails: Edges = {e: set() for e in within}
    runs = dict.fromkeys(within, NEVER)
    notes: dict[int, set[str]] = defaultdict(set)
    for ed in (us, jp, eu):

        def key(e: int, ed: Edition = ed) -> int:
            e = ed.joined.get(e, e)
            return partner.get(e, JAPAN + e) if ed is jp else e

        for all_, some in zip(
            (edges, tails), needs_of(ed, programs[ed.name], key, within), strict=True
        ):
            for e, tos in some.items():
                all_[e] |= tos
        owner = programs[ed.name].owner
        shown = ed.waits | {
            owner[pc]
            for back in ed.back
            for pc in (back - 2, back - 4, back - 6)
            if pc in owner and ed.graph.code[pc] == back - pc
        }
        read = ed.walk.reach(FRAME_WAIT[ed.name])
        for e in ed.lift:
            if (a := key(e)) in within:
                if e not in ed.joined:
                    runs[a] = min(runs[a], ed.first.get(e, NEVER))
                notes[a] |= {"waits"} if e in shown else set()
                notes[a] |= {"waits=read"} if e in read else set()
                over = max(ed.walk.leaves[e], default=0)
                notes[a] |= {"skips=2" if over > 4 else "skips"} if over else set()
        for at in {to for to, _ in ed.walk.pushed} & owner.keys():
            inside = "" if at == owner[at] else f"={address(at + JAPAN * (ed is jp))}"
            notes[key(owner[at])].add(f"pushed{inside}")
    for marks_of in notes.values():
        if "waits" in marks_of:
            marks_of.discard("waits=read")
    for a in cuts:
        notes[a].add("cut")
    low, high = UNPACKERS
    unpackers = {e for e in within if low <= e < high} | {*UNPACK_LISTS}
    ring = sorted(unpackers | {*UNPACK_NEEDS})
    order = {e: set(tos) for e, tos in edges.items()}
    for one, other in zip(ring, ring[1:] + ring[:1], strict=True):
        order[one].add(other)  # in a ring they are one group, so one batch
    for e in unpackers:
        notes[e].add("unpacker")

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
        lambda e: -1 if e in ring else place[e],  # the harness needs them: batch 1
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
        homes_of = [(us, e), (eu, e)] if e < JAPAN else []
        homes_of += [(jp, row["jp"])] if row["jp"] is not None else []
        share = max(busiest(ed, programs[ed.name], a) for ed, a in homes_of)
        row["play"] = share
        row["code"] = "hot" if share else "cold" if row["unrun"] < size[e] else "?"
        row["joined"] = sorted(
            [s for s, p in us.joined.items() if p == e]
            + [JAPAN + s for s, p in jp.joined.items() if p == row["jp"]]
        )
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
        "other numbers": sum(r["values"] for r in out),
        "ran on no route": sum(r["unrun"] for r in out),
        "waves": max(r["wave"] for r in out),
        "batches": max(r["batch"] for r in out),
    }


COLUMNS = (
    "jp",
    "joined",
    "class",
    "eu",
    "insns",
    "jp_new",
    "values",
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
    if name in ("callers", "callees", "tails", "joined"):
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
        print(ed.name, "ways out:", ways(ed))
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
