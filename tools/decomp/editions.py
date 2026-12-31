"""Align the programs of one game's editions, routine by routine (M4.1b).

Each cartridge is enumerated (``callgraph``) and its code is divided: every
instruction belongs to one routine, the one with the greatest start at or below
it among those that reach it (code shared by a jump counts once). An instruction
is compared in three parts:

- its **shape**: operation, sizes, registers and addressing modes;
- its **constants**: immediates, displacements, shift counts, I/O addresses;
- its **references**: addresses in the cartridge or in work RAM.

References are never compared as numbers. Routines are paired first by order and
by shape and constants; the pairs give a map from the addresses of one edition
to the other's (code from the pairs, data and work RAM by the majority of the
references to each address, both ways), the map proposes and corrects pairs, and
this repeats until neither changes. Each pair then has one class:

- ``same``: the same bytes, and each reference agrees with the map;
- ``moved``: only addresses differ, and each agrees with the map;
- ``tables``: as ``same`` or ``moved``, but a table that an instruction names has
  other content in the other edition;
- ``constants``: the same shape; a constant, or a data or work RAM reference
  that the map does not explain, differs;
- ``changed``: the shape differs, or a branch or call goes elsewhere;
- ``only``: a routine with no partner.

A table is taken to run from the address that an instruction names (or from the end
of the code there: a base may lie before its table) to the next address that any
instruction names, or to code (``Program.table``). So it can hold more than the
routine reads, or end too early where another name lies inside it. What is reached
only through a pointer in data, or through a register set elsewhere, is not looked at.

Data (what is no routine's code) is compared by content: equal runs at the same
or at another address; within what is left, pointers and offsets that agree with
the map (``pointers``); and the rest (``changed``). Of each class, the bytes in runs
of ``BLANK`` or more equal ones are also counted alone: mostly padding.

    ./invenv.sh python -m tools.decomp.editions OUT.json usa=ROM jp=ROM eu=ROM
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from array import array
from bisect import bisect_right
from collections import Counter, defaultdict
from collections.abc import Iterable, Mapping, Sequence
from dataclasses import dataclass, field
from difflib import SequenceMatcher
from functools import cached_property
from itertools import combinations
from pathlib import Path
from typing import Any

from tools.decomp.callgraph import Graph
from tools.decomp.m68k_decode import Insn

RAM = 0xE00000
CLASSES = ("same", "moved", "tables", "constants", "changed", "only")
DATA_CLASSES = ("same", "moved", "pointers", "changed", "only")
BLANK = 32
MAX_ROUNDS = 40
MIN_SIMILAR = 0.5  # of the instructions, for a pair the map does not name
MIN_GLOBAL = 8  # instructions, for a pair from anywhere in the program

Shape = tuple[Any, ...]
Refs = tuple[tuple[str, int], ...]


@dataclass(frozen=True)
class Token:
    shape: Shape
    constants: tuple[int, bytes]
    # (kind, address): "code" (a branch, jump or call), "imm32" (a number or an
    # address), "data" (any other), "number" (no cartridge or work RAM address)
    refs: Refs


def token(rom: bytes, insn: Insn) -> Token:
    op, hi = insn.op, insn.op >> 12
    raw = bytearray(rom[insn.pc + 2 : insn.pc + insn.length])
    masked, literal = op, 0
    if hi == 6:
        return Token((op >> 8,), (0, b""), (("code", insn.target or 0),))
    if hi == 7:
        masked = op & 0xFF00
    elif (hi == 5 and op & 0xC0 != 0xC0) or (
        hi == 0xE and op & 0xC0 != 0xC0 and not op & 0x20
    ):  # ADDQ and SUBQ; a shift by a number
        masked = op & 0xF1FF
    literal = op ^ masked
    layout: list[int] = []
    refs: list[tuple[str, int]] = []
    if op & 0xFB80 == 0x4880:  # MOVEM: its register list (EXT has none)
        layout.append(int.from_bytes(raw[:2], "big"))
    for kind, at, size, address in insn.operands:
        if kind == "index":
            layout.append(address)
        elif not (0x200 <= address < len(rom) or address >= RAM):
            refs.append(("number", address))
        elif insn.kind != "plain" and kind != "pcidx":
            refs.append(("code", address))
        else:
            refs.append((kind if kind == "imm32" else "data", address))
        if size == 4:  # an address has 24 bits: the byte above them is a constant
            at, size = at + 1, 3
        raw[at - 2 : at - 2 + size] = bytes(size)
    return Token((masked, insn.length, *layout), (literal, bytes(raw)), tuple(refs))


class Program:
    def __init__(
        self, name: str, rom: bytes, game: str, graph: Graph | None = None
    ) -> None:
        """``graph``: one that is built already, perhaps with fewer routines."""
        self.name, self.rom = name, rom
        if graph is None:
            graph = Graph(rom, game)
            graph.build()
        self.graph = graph
        self.starts = sorted(self.graph.routines)
        reached: dict[int, list[int]] = defaultdict(list)
        for start in self.starts:
            for pc in self.graph.routines[start].insns:
                reached[pc].append(start)
        self.owner: dict[int, int] = {}
        self.own: dict[int, list[int]] = {s: [] for s in self.starts}
        for pc in sorted(reached):
            by = reached[pc]
            self.owner[pc] = by[max(bisect_right(by, pc) - 1, 0)]
            self.own[self.owner[pc]].append(pc)
        self.tokens = {
            pc: token(rom, insn)
            for pc in reached
            if (insn := self.graph.decode(pc)) is not None
        }
        self.starts = [s for s in self.starts if self.own[s]]
        self.named = sorted(
            {x for t in self.tokens.values() for kind, x in t.refs if kind != "code"}
        )

    def size(self, start: int) -> int:
        return sum(self.graph.code[pc] for pc in self.own[start])

    def table(self, pc: int, x: int) -> range:
        """The bytes of the table that the instruction at pc names by x. They start at
        x, or after the code that x lies in, where the first index is above 0, and
        run to the next address that an instruction names, or to code. A table read
        backwards ends at x. None, if x lies in code that pc does not read."""
        code, how = self.graph.covered, self.graph.names_data(pc, x)
        if how == "end":
            at = x
            while not code[at - 1]:
                at -= 1
            return range(at, x)
        if how == "code" or (code[x] and not how):
            return range(0)
        at = x
        while at < len(code) and code[at]:
            at += 1
        after = bisect_right(self.named, at)
        end = min([*self.named[after : after + 1], len(code)])
        return range(at, next((e for e in range(at, end) if code[e]), end))

    def code(self, start: int) -> bytes:
        return b"".join(
            self.rom[pc : pc + self.graph.code[pc]] for pc in self.own[start]
        )


def blank(rom: bytes) -> bytearray:
    """Per byte: 1 in a run of BLANK or more equal bytes."""
    out = bytearray(len(rom))
    for m in re.finditer(rb"(.)\1{%d,}" % (BLANK - 1), rom, re.DOTALL):
        out[m.start() : m.end()] = b"\1" * (m.end() - m.start())
    return out


def blocks(a: Sequence[Any], b: Sequence[Any]) -> list[tuple[int, int, int]]:
    found = SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks()
    return [(m.a, m.b, m.size) for m in found if m.size]


def runs(
    a: bytes, b: bytes, lo: int, hi: int, start: int, end: int, window: int
) -> list[tuple[int, int, int]]:
    """Equal runs (at a, at b, bytes) of a[lo:hi] and b[start:end], in the order of
    a, grown from each window of ``window`` bytes that b[start:end] holds once."""
    where: dict[bytes, int] = {}
    for j in range(start, end - window + 1, 2):
        w = b[j : j + window]
        where[w] = -1 if w in where else j
    out: list[tuple[int, int, int]] = []
    i = floor = lo
    while i <= hi - window:
        j = where.get(a[i : i + window], -1)
        if j < 0:
            i += 1  # b's windows start at even addresses: a run may lie an odd way off
            continue
        n = window
        while i + n < hi and j + n < end and a[i + n] == b[j + n]:
            n += 1
        while i > floor and j > start and a[i - 1] == b[j - 1]:
            i, j, n = i - 1, j - 1, n + 1
        out.append((i, j, n))
        i = floor = i + n
    return out


def longest_first(found: list[tuple[int, int, int]]) -> list[tuple[int, int, int]]:
    """Of two runs that want the same bytes of b, the longer one is the better proof."""
    return sorted(found, key=lambda r: -r[2])


@dataclass
class Votes:
    """How often a reference to each address of one edition stands where the other
    edition refers to each address."""

    there: dict[int, Counter[int]] = field(default_factory=lambda: defaultdict(Counter))
    back: dict[int, Counter[int]] = field(default_factory=lambda: defaultdict(Counter))

    def add(self, a: int, b: int) -> None:
        self.there[a][b] += 1
        self.back[b][a] += 1

    @staticmethod
    def leader(own: int, votes: Counter[int]) -> int | None:
        """The most frequent; of two that are, the same address, or none."""
        top = votes.most_common(2)
        if len(top) == 1 or top[0][1] > top[1][1]:
            return top[0][0]
        return own if votes[own] == top[0][1] else None

    def table(self) -> dict[int, int]:
        out = {}
        for a, votes in self.there.items():
            b = self.leader(a, votes)
            if b is not None and self.leader(b, self.back[b]) == a:
                out[a] = b
        return out


class Alignment:
    def __init__(self, a: Program, b: Program) -> None:
        self.a, self.b = a, b
        self.pairs: dict[int, int] = {}
        self.code: dict[int, int] = {}  # instruction -> its partner
        self.refs: dict[int, int] = {}  # data and work RAM address -> its partner
        self.rounds = 0
        self._similar: dict[tuple[int, int], float] = {}
        self._matches: dict[tuple[int, int], list[tuple[int, int]]] = {}
        self.place = array("i", [-1]) * len(a.rom)  # each byte -> its partner's
        self._align()
        self._place()

    # -- comparing two routines -------------------------------------------
    def similar(self, x: int, y: int) -> float:
        if (x, y) not in self._similar:
            p = [self.a.tokens[pc].shape for pc in self.a.own[x]]
            q = [self.b.tokens[pc].shape for pc in self.b.own[y]]
            self._similar[x, y] = (
                2 * sum(n for _, _, n in blocks(p, q)) / (len(p) + len(q))
            )
        return self._similar[x, y]

    def matches(self, x: int, y: int) -> list[tuple[int, int]]:
        """The instructions of routine x with a partner of the same shape in y."""
        if (x, y) not in self._matches:
            p, q = self.a.own[x], self.b.own[y]
            shapes = [self.a.tokens[pc].shape for pc in p]
            others = [self.b.tokens[pc].shape for pc in q]
            if shapes == others:
                found = list(zip(p, q, strict=True))
            else:
                found = [
                    (p[i + k], q[j + k])
                    for i, j, n in blocks(shapes, others)
                    for k in range(n)
                ]
            self._matches[x, y] = found
        return self._matches[x, y]

    def alike(self, x: int, y: int) -> int:
        """How many of these agree in their constants too: what tells two routines
        of one shape apart."""
        return sum(
            self.a.tokens[p].constants == self.b.tokens[q].constants
            for p, q in self.matches(x, y)
        )

    # -- the fixed point --------------------------------------------------
    def _align(self) -> None:
        self._by_order()
        last: dict[int, int] = {}
        while self.rounds < MAX_ROUNDS:
            self.rounds += 1
            calls = self._map()
            if self.pairs == last:
                break
            last = dict(self.pairs)
            self._by_votes(calls)
            self._by_neighbours()
            self._by_likeness()
        else:
            raise SystemExit("the alignment did not settle")

    def _by_order(self) -> None:
        def keys(p: Program) -> list[int]:
            return [
                hash(
                    tuple(
                        (p.tokens[pc].shape, p.tokens[pc].constants) for pc in p.own[s]
                    )
                )
                for s in p.starts
            ]

        for i, j, n in blocks(keys(self.a), keys(self.b)):
            for k in range(n):
                self.pairs[self.a.starts[i + k]] = self.b.starts[j + k]

    def _map(self) -> Votes:
        """The address maps from the pairs, and the votes for routines."""
        self.code = {}
        for x, y in self.pairs.items():
            self.code.update(self.matches(x, y))
            self.code[x] = y
        calls, data = Votes(), Votes()
        for pc, other in self.code.items():
            p, q = self.a.tokens[pc], self.b.tokens[other]
            if p.shape != q.shape:
                continue
            for (kind, x), (_, y) in zip(p.refs, q.refs, strict=True):
                if kind == "code":
                    calls.add(x, y)
                if kind == "data":  # a table's base may lie over code
                    data.add(x, y)
        self.refs = data.table()
        return calls

    def _pair(self, x: int, y: int) -> None:
        for other in [k for k, v in self.pairs.items() if v == y]:
            del self.pairs[other]
        self.pairs[x] = y

    def _by_votes(self, calls: Votes) -> None:
        for x, y in sorted(calls.table().items()):
            if not self.a.own.get(x) or not self.b.own.get(y) or self.pairs.get(x) == y:
                continue
            new = self.similar(x, y)
            rivals = [(x, self.pairs[x])] if x in self.pairs else []
            rivals += [(k, v) for k, v in self.pairs.items() if v == y]
            if all(
                (new, self.alike(x, y)) >= (self.similar(*r), self.alike(*r))
                for r in rivals
            ) and (rivals or new >= MIN_SIMILAR / 2):
                self._pair(x, y)

    def _by_neighbours(self) -> None:
        """Pairs in the gaps between two pairs of neighbours, in their order."""
        there = {s: i for i, s in enumerate(self.b.starts)}
        taken = set(self.pairs.values())
        gap: list[int] = []
        last = -1
        for s in [*self.a.starts, None]:
            if s is not None and s not in self.pairs:
                gap.append(s)
                continue
            here = there[self.pairs[s]] if s is not None else len(self.b.starts)
            if gap:
                free = [y for y in self.b.starts[last + 1 : here] if y not in taken]
                scored = sorted(
                    ((self.similar(x, y), -i, -j) for i, x in enumerate(gap)
                     for j, y in enumerate(free)), reverse=True)  # fmt: skip
                done: list[tuple[int, int]] = []
                for score, ni, nj in scored:
                    if score < MIN_SIMILAR:
                        break
                    if all(ni != p and nj != q for p, q in done):
                        done.append((ni, nj))
                        self.pairs[gap[-ni]] = free[-nj]
            gap = []
            last = here

    def _by_likeness(self) -> None:
        """What is left, anywhere in the program: each other's best partner."""
        taken = set(self.pairs.values())
        left = [s for s in self.a.starts if s not in self.pairs]
        free = [s for s in self.b.starts if s not in taken]
        left = [s for s in left if len(self.a.own[s]) >= MIN_GLOBAL]
        free = [s for s in free if len(self.b.own[s]) >= MIN_GLOBAL]
        best: dict[int, tuple[float, int]] = {}
        back: dict[int, tuple[float, int]] = {}
        for x in left:
            for y in free:
                n, m = len(self.a.own[x]), len(self.b.own[y])
                if 2 * min(n, m) < MIN_SIMILAR * (n + m):
                    continue
                score = self.similar(x, y)
                if score >= MIN_SIMILAR:
                    best[x] = max(best.get(x, (0.0, 0)), (score, y))
                    back[y] = max(back.get(y, (0.0, 0)), (score, x))
        for x, (_, y) in best.items():
            if back[y][1] == x:
                self.pairs[x] = y

    # -- data -------------------------------------------------------------
    def _place(self) -> None:
        """Where each byte of a is in b: code from the pairs, data from its content
        and from the references, and what lies between two placed bytes."""
        a, b, place = self.a.rom, self.b.rom, self.place
        code_a, code_b = self.a.graph.covered, self.b.graph.covered
        taken = bytearray(len(b))

        def put(x: int, y: int, n: int) -> None:
            for k in range(n):
                if code_b[y + k] and not code_a[x + k]:
                    continue  # data here, but b lists it as code
                if place[x + k] < 0 and not taken[y + k]:
                    place[x + k] = y + k
                    taken[y + k] = 1

        for pc, other in self.code.items():
            n = self.a.graph.code[pc]
            if n == self.b.graph.code[other]:
                put(pc, other, n)
        still = [
            (x, x, 32)
            for x in range(0, min(len(a), len(b)) - 31, 2)
            if a[x : x + 32] == b[x : x + 32] and len(set(a[x : x + 32])) > 2
        ]
        for x, y, n in still + longest_first(runs(a, b, 0, len(a), 0, len(b), 32)):
            put(x, y, n)
        for x, y in self.refs.items():
            if x < len(a) and y < len(b):
                put(x, y, 1)
        for window in (12, 6, 0):
            for lo, hi in list(self._unplaced()):
                start = place[lo - 1] + 1 if lo else 0
                end = place[hi] if hi < len(a) else len(b)
                if end < start or (window and end - start > 0x20000):
                    continue
                if window:
                    for x, y, n in longest_first(
                        runs(a, b, lo, hi, start, end, window)
                    ):
                        put(x, y, n)
                elif end - start == hi - lo:
                    put(lo, start, hi - lo)

    def _unplaced(self) -> Iterable[tuple[int, int]]:
        lo = -1
        for x, y in enumerate(self.place):
            if y < 0 and lo < 0:
                lo = x
            elif y >= 0 and lo >= 0:
                yield lo, x
                lo = -1
        if lo >= 0:
            yield lo, len(self.place)

    def _address(self, x: int) -> bool:
        """The bytes at x, placed but not equal, are part of a pointer or of an
        offset that leads to the same thing in both."""
        a, b, place = self.a.rom, self.b.rom, self.place
        for at in (x & ~1, (x & ~1) - 2):  # a longword pointer
            if place[at] >= 0:
                v = int.from_bytes(a[at : at + 4], "big")
                w = int.from_bytes(b[place[at] : place[at] + 4], "big")
                if 0x200 <= v < len(a) and w == place[v]:
                    return True
        at = x & ~1  # an offset from its own address
        v = at + int.from_bytes(a[at : at + 2], "big", signed=True)
        w = place[at] + int.from_bytes(b[place[at] : place[at] + 2], "big", signed=True)
        return 0x200 <= v < len(a) and self.code.get(v) == w

    @cached_property
    def kinds(self) -> tuple[bytearray, bytearray]:
        return self.data_classes()

    def data_classes(self) -> tuple[bytearray, bytearray]:
        """Per byte: 0 code, else 1 + index in DATA_CLASSES, for a and for b."""
        a, b = self.a.rom, self.b.rom
        out, back = bytearray(len(a)), bytearray(len(b))
        for y in range(len(b)):
            if not self.b.graph.covered[y]:
                back[y] = 1 + DATA_CLASSES.index("only")
        for x, y in enumerate(self.place):
            if self.a.graph.covered[x]:
                continue
            if y < 0:
                kind = "only"
            elif a[x] == b[y]:
                kind = "same" if x == y else "moved"
            else:
                kind = "pointers" if self._address(x) else "changed"
            out[x] = 1 + DATA_CLASSES.index(kind)
            if y >= 0:
                back[y] = out[x]
        return out, back

    # -- classes ----------------------------------------------------------
    def agrees(self, kind: str, x: int, y: int) -> bool:
        if kind in ("imm32", "number") and x == y:
            return True
        if self.code.get(x) == y:
            return True
        if x >= len(self.a.rom):
            return self.refs.get(x) == y
        if self.a.graph.covered[x]:  # a base that lies inside code
            return self.place[x] == y or self.refs.get(x) == y
        if self.place[x] >= 0:  # its content says where
            return self.place[x] == y
        return self.refs.get(x) == y

    def differences(self, x: int, y: int) -> list[tuple[int, int, str]]:
        """(instruction, its partner, what differs) in the paired instructions."""
        out = []
        for pc, other in self.matches(x, y):
            p, q = self.a.tokens[pc], self.b.tokens[other]
            if p.constants != q.constants:
                out.append((pc, other, "constant"))
            for (kind, r), (kind_b, t) in zip(p.refs, q.refs, strict=True):
                if not self.agrees(kind, r, t):
                    if kind != kind_b or kind in ("imm32", "number"):
                        what = "constant"
                    elif kind == "code" or r in self.a.owner or t in self.b.owner:
                        what = "code"
                    else:
                        what = "address"
                    out.append((pc, other, what))
        return out

    def tables(self, x: int, y: int) -> list[tuple[int, int]]:
        """The tables that the paired instructions of x and y name and that differ."""
        named = {
            (pc, other, r, t)
            for pc, other in self.matches(x, y)
            for (kind, r), (_, t) in zip(
                self.a.tokens[pc].refs, self.b.tokens[other].refs, strict=True
            )
            # MOVEA.L #n,An takes an address; another equal number may be a number
            if kind == "data" or r != t or self.a.tokens[pc].shape[0] & 0xF1FF == 0x207C
            if kind in ("data", "imm32")
            if 0x200 <= r < len(self.a.rom) and 0x200 <= t < len(self.b.rom)
        }
        other = {DATA_CLASSES.index("changed") + 1, DATA_CLASSES.index("only") + 1}
        here, there = self.kinds
        return sorted(
            {
                (r, t)
                for pc, q, r, t in named
                if other & {here[k] for k in self.a.table(pc, r)}
                or other & {there[k] for k in self.b.table(q, t)}
            }
        )

    def classify(self, x: int, y: int) -> str:
        found = self.matches(x, y)
        if not len(found) == len(self.a.own[x]) == len(self.b.own[y]):
            return "changed"
        what = {w for _, _, w in self.differences(x, y)}
        if "code" in what:
            return "changed"
        if what:
            return "constants"
        if self.tables(x, y):
            return "tables"
        return "same" if self.a.code(x) == self.b.code(y) else "moved"

    def rows(self) -> list[dict[str, Any]]:
        out = []
        for x in self.a.starts:
            y = self.pairs.get(x)
            row: dict[str, Any] = {"a": x, "a_bytes": self.a.size(x)}
            if y is None:
                row["class"] = "only"
            else:
                found = self.matches(x, y)
                row |= {"b": y, "b_bytes": self.b.size(y), "class": self.classify(x, y)}
                if row["class"] in ("constants", "changed"):
                    row["a_new"] = row["a_bytes"] - sum(
                        self.a.graph.code[p] for p, _ in found
                    )
                    row["b_new"] = row["b_bytes"] - sum(
                        self.b.graph.code[q] for _, q in found
                    )
                    row["differs"] = dict(
                        Counter(w for _, _, w in self.differences(x, y))
                    )
            out.append(row)
        taken = set(self.pairs.values())
        out += [
            {"b": y, "b_bytes": self.b.size(y), "class": "only"}
            for y in self.b.starts
            if y not in taken
        ]
        return out


def grouped(
    names: Sequence[str], pairs: Mapping[tuple[str, str], Alignment]
) -> tuple[list[dict[str, Any]], int]:
    """One row per routine of the whole game: its address and bytes in each edition
    that has it, and its class (the farthest apart of its editions; ``only`` when an
    edition lacks it). Also how many pairs of the later editions disagree with what
    their pairs with the earlier ones lead to."""
    rows: list[dict[str, Any]] = []
    of: dict[tuple[str, int], int] = {}
    torn = 0
    for (first, second), al in pairs.items():
        for r in al.rows():
            x, y = r.get("a"), r.get("b")
            here = [
                of.get((n, s)) for n, s in ((first, x), (second, y)) if s is not None
            ]
            known = [i for i in here if i is not None]
            both = known and {first, second} <= set(rows[known[0]]["at"])
            if len(set(known)) > 1 or (both and None in here):
                torn += 1
                continue
            if known:
                row = rows[known[0]]
            else:
                row = {"at": {}, "bytes": {}, "pairs": {}}
                rows.append(row)
            for name, s, n in ((first, x, "a_bytes"), (second, y, "b_bytes")):
                if s is not None:
                    row["at"][name], row["bytes"][name] = s, r[n]
                    of[name, s] = known[0] if known else len(rows) - 1
            if x is not None and y is not None:
                row["pairs"][f"{first}-{second}"] = r["class"]
    for row in rows:
        whole = len(row["at"]) == len(names)
        found = [CLASSES.index(c) for c in row["pairs"].values()]
        row["class"] = CLASSES[max(found)] if whole and found else "only"
    return rows, torn


def summary(al: Alignment) -> dict[str, Any]:
    rows = al.rows()
    routines = {
        c: {
            "routines": sum(1 for r in rows if r["class"] == c),
            "a_bytes": sum(r.get("a_bytes", 0) for r in rows if r["class"] == c),
            "b_bytes": sum(r.get("b_bytes", 0) for r in rows if r["class"] == c),
        }
        for c in CLASSES
    }
    here, there = al.kinds
    data = {}
    for i, c in enumerate(DATA_CLASSES):
        data[c] = {"a_bytes": here.count(i + 1), "b_bytes": there.count(i + 1)}
        for side, kinds, p in (("a", here, al.a), ("b", there, al.b)):
            data[c][f"{side}_blank"] = sum(
                k == i + 1 and e for k, e in zip(kinds, blank(p.rom), strict=True)
            )
    return {
        "rounds": al.rounds,
        "routines": routines,
        "unpaired_in_changed": {
            k: sum(r.get(f"{k[0]}_new", 0) for r in rows)
            for k in ("a_bytes", "b_bytes")
        },
        "data": data,
    }


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("out", type=Path)
    ap.add_argument("editions", nargs="+", metavar="NAME=ROM")
    ap.add_argument("--game", default="sor3")
    args = ap.parse_args(argv)
    programs = {}
    for spec in args.editions:
        name, _, path = spec.partition("=")
        programs[name] = Program(name, Path(path).read_bytes(), args.game)
    names = list(programs)
    pairs = {
        (x, y): Alignment(programs[x], programs[y]) for x, y in combinations(names, 2)
    }
    rows, torn = grouped(names, pairs)
    report: dict[str, Any] = {
        "game": args.game,
        "editions": {
            n: {
                "rom_sha256": hashlib.sha256(p.rom).hexdigest(),
                "routines": len(p.starts),
                "code_bytes": len(p.rom) - p.graph.covered.count(0),
            }
            for n, p in programs.items()
        },
        "pairs": {f"{x}-{y}": summary(al) for (x, y), al in pairs.items()},
        "all": {
            c: {
                "routines": sum(1 for r in rows if r["class"] == c),
                "bytes": {
                    n: sum(r["bytes"].get(n, 0) for r in rows if r["class"] == c)
                    for n in names
                },
            }
            for c in CLASSES
        },
        "torn": torn,
    }
    text = json.dumps(report, indent=1)
    lines = [
        json.dumps(
            [
                r["class"],
                *(f"{r['at'][n]:06X}" if n in r["at"] else None for n in names),
                *(r["bytes"].get(n, 0) for n in names),
            ]
        )
        for r in rows
    ]
    columns = ["class", *names, *(f"{n}_bytes" for n in names)]
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(
        f'{text[:-2]},\n "columns": {json.dumps(columns)},\n "rows": [\n  '
        + ",\n  ".join(lines)
        + "\n ]\n}\n"
    )
    for title, block in report["pairs"].items():
        print(title)
        for c in CLASSES:
            r, d = block["routines"][c], block["data"].get(c)
            print(
                f"  {c:10}{r['routines']:6}{r['a_bytes']:9,}{r['b_bytes']:9,}"
                + (f"   data {d['a_bytes']:11,}{d['b_bytes']:11,}" if d else "")
            )
        d = block["data"]["pointers"]
        print(f"  pointers{'':17}data {d['a_bytes']:11,}{d['b_bytes']:11,}")
    print("all", {c: v["routines"] for c, v in report["all"].items()}, "torn", torn)
    return 0


if __name__ == "__main__":
    sys.exit(main())
