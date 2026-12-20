"""Static routine enumeration of a 68000 cartridge (M2.2a, master plan §5.2).

Writes ``<game>_manifest.json``: every routine static analysis reaches,
with its entry, its instructions (as byte ranges), its callers and the
jump tables it dispatches through.

Method (cartridge bytes only; no symbol file):

1. **Roots.** The exception vectors (reset and every handler the vector
   table names), plus ``--extra`` entries a caller passes.
2. **Recursive descent** (``m68k_decode``). From each root, follow every
   branch, ``DBcc``, ``BRA`` and ``JMP`` inside the routine; a ``BSR`` or
   ``JSR`` to a static address makes a new root. ``JMP``/``JSR
   d8(PC,Xn)`` follows the PC-relative table there, and ``JMP``/``JSR
   (An)`` after a ``MOVE.W/L d8(PC,Xn)`` table read follows that table
   (the translator's scanners, ``tools.host_ref.m68k.aot_recomp``).
   A ``JMP (An)`` whose table is a longword table read just before it, or
   a table picked from another table (two indexed reads, such as *SoR2*'s
   stage x area dispatches at ``$003176`` and ``$009382``), dispatches to
   handlers: each target becomes a new root (``"how": "jump-table"``, its
   caller the ``JMP``). A single inline table's targets stay code of the
   jumping routine (switch cases).
3. **Address constants.** Every decoded instruction's address operands
   (``abs.W``, ``abs.L``, ``d16(PC)``, ``#imm.L``) that point into the
   cartridge are looked at: a run of two or more longwords that all point
   to plausible code is a pointer table and each entry becomes a root;
   otherwise an address that is itself plausible code becomes a root.
4. Steps 2 and 3 repeat until nothing new is found.
5. **Pointer runs in data.** Every run of two or more longwords outside
   known code that all point into the cartridge (object handler, script
   and state tables that no instruction names directly) is read; each
   entry that is plausible code and either is a known instruction start or
   follows a terminating instruction (``RTS``, ``RTE``, ``RTR``, ``BRA``,
   ``JMP``) becomes a root (``"how": "data-pointer"``). Steps 2-4 then run
   again, and step 5 repeats until nothing new is found.
6. **After a return.** When step 5 finds nothing, the address right after
   each known ``RTS``, ``RTE``, ``RTR``, ``BRA`` or ``JMP`` that is not yet
   code is tried; plausible code there becomes a root (``"how":
   "after-return"``: object state handlers that data records name with a
   lone longword). Then steps 2-6 repeat.
7. **Data records.** When step 6 finds nothing, longword pointers into the
   cartridge outside known code are grouped into clusters (each within
   ``CLUSTER_GAP`` bytes of the last: the pointer fields of one record,
   such as an enemy definition). In a cluster where at least one entry is
   a known instruction start or follows a terminating instruction, every
   entry that is plausible code becomes a root (``"how":
   "record-pointer"``). Then steps 2-7 repeat.

"Plausible code": every instruction reachable inside the routine is a
legal 68000 instruction, every branch stays in the cartridge on an even
address, and no instruction starts inside an instruction already known as
code or ends across the start of one. Roots found only by step 3 are
marked ``"how": "pointer"``; ``verify_coverage.py dynamic`` says which of
them ran.

    ./invenv.sh python -m tools.decomp.callgraph ROM OUT.json [--game sor2]
"""

from __future__ import annotations

import argparse
import hashlib
import json
import sys
from collections.abc import Iterable, Sequence
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

from tools.decomp.m68k_decode import (
    KIND_BRANCH,
    KIND_CALL,
    KIND_JUMP,
    KIND_RETURN,
    KIND_STOP,
    Insn,
    decode,
)
from tools.host_ref.m68k.aot_recomp import RomReader, _scan_ptr_jump_table

MAX_ROUTINE_INSNS = 20000
PLAUSIBLE_INSNS = 4000
MIN_POINTER_TABLE = 2
CLUSTER_GAP = 12

# Cartridge ranges that are not 68000 code, per game (end exclusive).
DATA_REGIONS: dict[str, list[tuple[int, int]]] = {
    "sor1": [(0x000000, 0x000200)],
    "sor2": [(0x000000, 0x000200)],
}


MAX_TABLE = 256

# An address register's value along one straight-line path: ("const", set of
# addresses), ("ptrs", set of addresses read from longword pointer tables,
# whose ends are not known, so an entry must also look like a routine
# start), ("indexed", set of table bases: address = base + unknown index),
# or absent when unknown. The third field counts the indexed table reads
# that made the value (a self-relative word table or a longword pointer
# table read at base + index): 2 or more is a table picked from a table.
AVal = tuple[str, frozenset[int], int]


def _s16(v: int) -> int:
    return v - 0x10000 if v & 0x8000 else v


def _s8(v: int) -> int:
    return v - 0x100 if v & 0x80 else v


def areg_writes(insn: Insn) -> set[int]:
    """Address registers an instruction may change (conservative)."""
    op = insn.op
    out: set[int] = set()
    hi = op >> 12
    mode, reg = (op >> 3) & 7, op & 7
    if mode in (3, 4) and hi not in (0x6, 0x7):
        out.add(reg)  # (An)+ / -(An) source or only operand
    if hi in (1, 2, 3):
        dmode, dreg = (op >> 6) & 7, (op >> 9) & 7
        if dmode in (1, 3, 4):
            out.add(dreg)
    if (op & 0xF1C0) == 0x41C0 or (
        hi in (0x9, 0xD, 0xB) and ((op >> 6) & 3) == 3 and hi != 0xB
    ):
        out.add((op >> 9) & 7)  # LEA, ADDA, SUBA
    if (op & 0xFB80) == 0x4880 and op & 0x0400:
        out.update(range(8))  # MOVEM to registers
    if (op & 0xFFF0) in (0x4E50, 0x4E60) or (op & 0xFFF8) == 0x4E58:
        out.add(op & 7)  # LINK, MOVE USP, UNLK
    if hi == 0xC and ((op >> 3) & 0x3F) in (0x29, 0x31):
        out.update({(op >> 9) & 7, op & 7})  # EXG with an address register
    return out


@dataclass
class Routine:
    start: int
    how: str
    insns: set[int] = field(default_factory=set)
    callers: set[int] = field(default_factory=set)
    calls: set[int] = field(default_factory=set)
    jump_tables: set[int] = field(default_factory=set)
    dynamic_sites: set[int] = field(default_factory=set)
    call_sites: set[tuple[int, int]] = field(default_factory=set)
    jump_sites: set[tuple[int, int]] = field(default_factory=set)


class Graph:
    def __init__(self, rom: bytes, game: str) -> None:
        self.data = rom
        self.rom = RomReader(rom)
        self.size = len(rom)
        self.game = game
        self.data_regions = DATA_REGIONS.get(game, [(0, 0x200)])
        self._decoded: dict[int, Insn | None] = {}
        self.routines: dict[int, Routine] = {}
        self.code: dict[int, int] = {}  # instruction start -> length
        self.covered = bytearray(len(rom))  # 2 at an instruction start, 1 inside one
        self.tables: dict[int, dict[str, Any]] = {}
        self.rejected: set[int] = set()
        self._checking = 0  # inside a plausibility walk
        self.sweep = True  # step 5: pointer runs in data

    def decode(self, pc: int) -> Insn | None:
        if pc not in self._decoded:
            ok = self.in_rom(pc) and not self.in_data(pc)
            self._decoded[pc] = decode(self.data, pc) if ok else None
        return self._decoded[pc]

    def in_data(self, addr: int) -> bool:
        return any(a <= addr < b for a, b in self.data_regions)

    def in_rom(self, addr: int) -> bool:
        return 0x200 <= addr < self.size and (addr & 1) == 0

    def note_table(
        self, base: int, kind: str, targets: Sequence[int], site: int
    ) -> None:
        t = self.tables.setdefault(
            base, {"base": base, "kind": kind, "entries": set(), "sites": set()}
        )
        t["entries"].update(targets)
        t["sites"].add(site)

    # -- table reading ----------------------------------------------------
    def self_relative(self, bases: Iterable[int]) -> set[int]:
        """Entries e + s16(word at e) of self-relative word tables at bases."""
        out: set[int] = set()
        for base in bases:
            bound = None
            e = base
            for _ in range(MAX_TABLE):
                w = self.rom.u16(e)
                if w is None or (bound is not None and e >= bound):
                    break
                t = (e + _s16(w)) & 0xFFFFFF
                if not self.in_rom(t) or w == 0:
                    break
                out.add(t)
                if t > base:
                    bound = t if bound is None else min(bound, t)
                e += 2
        return out

    def pc16_table(self, base: int) -> list[int]:
        """``JMP d8(PC,Xn)`` word table: entries base + s16(word), stopping
        before the lowest target found so far (cases follow their table)."""
        out: list[int] = []
        bound = None
        e = base
        for _ in range(MAX_TABLE):
            w = self.rom.u16(e)
            if w is None or w == 0 or (bound is not None and e >= bound):
                break
            t = (base + _s16(w)) & 0xFFFFFF
            if not self.in_rom(t) or self.decode(t) is None:
                break
            out.append(t)
            if t > base:
                bound = t if bound is None else min(bound, t)
            e += 2
        return out

    def routine_start(self, t: int) -> bool:
        """A pointer-table entry that can start code: a known instruction
        start, or the address after a terminating instruction."""
        return self.covered[t] == 2 or self.after_terminator(t)

    def pointers(self, bases: Iterable[int]) -> set[int]:
        """Longword ROM pointers in tables at bases."""
        out: set[int] = set()
        for base in bases:
            e = base
            for _ in range(MAX_TABLE):
                v = self.rom.u32(e)
                if v is None or v > 0xFFFFFF or not self.in_rom(v):
                    break
                out.add(v)
                e += 4
        return out

    def branch_table(self, bases: Iterable[int]) -> set[int]:
        """Entries of tables of BRA/JMP instructions at bases."""
        out: set[int] = set()
        for base in bases:
            e = base
            for _ in range(MAX_TABLE):
                insn = self.decode(e)
                if insn is None or insn.kind != KIND_JUMP or insn.target is None:
                    break
                out.add(e)
                e += insn.length
        return out

    def track(self, insn: Insn, regs: dict[int, AVal]) -> None:
        """Update the address-register values after one instruction."""
        op = insn.op
        mode, reg = (op >> 3) & 7, op & 7
        an = (op >> 9) & 7
        ext = self.rom.u16(insn.pc + 2)
        val: AVal | None = None
        written = areg_writes(insn)
        if (op & 0xF1C0) == 0x41C0:  # LEA <ea>,An
            if mode == 7 and reg in (0, 1, 2):
                val = ("const", frozenset({insn.addresses[0][1]}), 0)
            elif mode == 7 and reg == 3 and ext is not None:
                val = (
                    "indexed",
                    frozenset({(insn.pc + 2 + _s8(ext & 0xFF)) & 0xFFFFFF}),
                    0,
                )
            elif mode == 2 and reg in regs:
                val = regs[reg]
            elif (
                mode == 5
                and ext is not None
                and regs.get(reg, ("", None))[0] in ("const", "ptrs")
            ):
                val = (
                    "const",
                    frozenset((x + _s16(ext)) & 0xFFFFFF for x in regs[reg][1]),
                    regs[reg][2],
                )
            elif mode == 6 and ext is not None and reg in regs:
                d8 = _s8(ext & 0xFF)
                val = (
                    "indexed",
                    frozenset((x + max(d8, 0)) & 0xFFFFFF for x in regs[reg][1]),
                    regs[reg][2],
                )
        elif (op & 0xF1C0) == 0x2040:  # MOVEA.L <ea>,An
            if mode == 7 and reg == 4:
                val = ("const", frozenset({insn.addresses[0][1]}), 0)
            elif mode == 7 and reg in (0, 1, 2):
                v = self.rom.u32(insn.addresses[0][1])
                if v is not None and self.in_rom(v & 0xFFFFFF):
                    val = ("const", frozenset({v & 0xFFFFFF}), 0)
            elif mode == 7 and reg == 3 and ext is not None:
                val = (
                    "ptrs",
                    frozenset(
                        self.pointers({(insn.pc + 2 + _s8(ext & 0xFF)) & 0xFFFFFF})
                    ),
                    1,
                )
            elif mode == 1 and reg in regs:
                val = regs[reg]
            elif mode in (2, 5) and regs.get(reg, ("", None))[0] in ("const", "ptrs"):
                d = _s16(ext) if mode == 5 and ext is not None else 0
                val = (
                    "ptrs",
                    frozenset(
                        self.pointers({(x + d) & 0xFFFFFF for x in regs[reg][1]})
                    ),
                    regs[reg][2],
                )
            elif mode == 6 and ext is not None and reg in regs:
                d8 = _s8(ext & 0xFF)
                val = (
                    "ptrs",
                    frozenset(
                        self.pointers(
                            {(x + max(d8, 0)) & 0xFFFFFF for x in regs[reg][1]}
                        )
                    ),
                    regs[reg][2] + 1,
                )
        elif (op & 0xF1C0) in (0xD0C0, 0xD1C0):  # ADDA.W/L <ea>,An
            if (op & 0x0100) == 0 and mode == 2 and reg == an and an in regs:
                kind, xs, depth = regs[an]
                val = (
                    "const",
                    frozenset(
                        self.self_relative(xs)
                        if kind == "indexed"
                        else {(x + _s16(self.rom.u16(x) or 0)) & 0xFFFFFF for x in xs}
                    ),
                    depth + (kind == "indexed"),
                )
            elif mode == 0 and an in regs:
                val = ("indexed", regs[an][1], regs[an][2])
        for r in written:
            regs.pop(r, None)
        if val is not None and val[1]:
            regs[an] = val

    def table_levels(self, insn: Insn, regs: dict[int, AVal]) -> int:
        """Indexed table reads behind a JMP/JSR (An) or d16(An): the reads
        that made An, plus one when An indexes a table of BRA/JMPs."""
        reg = insn.op & 7
        if reg not in regs:
            return 0
        kind, _, depth = regs[reg]
        return depth + (kind == "indexed")

    def computed_targets(self, insn: Insn, regs: dict[int, AVal]) -> list[int]:
        """Targets of JMP/JSR (An) or d16(An) from the tracked value of An."""
        mode, reg = (insn.op >> 3) & 7, insn.op & 7
        if mode not in (2, 5) or reg not in regs:
            return []
        kind, xs, _ = regs[reg]
        d = _s16(self.rom.u16(insn.pc + 2) or 0) if mode == 5 else 0
        if kind == "ptrs":
            return sorted(
                t for t in ((x + d) & 0xFFFFFF for x in xs) if self.routine_start(t)
            )
        if kind == "const":
            return sorted((x + d) & 0xFFFFFF for x in xs)
        return sorted(self.branch_table((x + d) & 0xFFFFFF for x in xs))

    # -- one routine ------------------------------------------------------
    def successors(
        self,
        insn: Insn,
        pending: list[tuple[int, int]],
        regs: dict[int, AVal],
        r: Routine,
    ) -> tuple[list[int], list[int]]:
        """(intra-routine successors, call targets) of one instruction.

        A ``JMP`` through a longword table read just before it (``ptr32``)
        or through a ``tracked`` table picked from another table (two or
        more indexed table reads, ``table_levels``: the stage x area
        dispatches at ``$003176`` and ``$009382``) ends the routine there:
        each target is a routine of its own (``r.jump_sites``, rooted as
        ``"jump-table"``), like a call's target. The targets of a single
        indexed table (``pc16``, a word-pointer table, a tracked
        ``+$CE`` move table right after its ``JMP``) stay code of the
        jumping routine: case arms its C switch holds."""
        if insn.pc_index_read is not None:
            pending.append(insn.pc_index_read)
        nxt = insn.pc + insn.length
        if insn.kind in (KIND_RETURN, KIND_STOP):
            return [], []
        if insn.kind == KIND_BRANCH:
            return [nxt] + ([insn.target] if insn.target is not None else []), []
        if insn.kind in (KIND_JUMP, KIND_CALL):
            own_roots = False  # targets from a tracked or ptr32 table
            if insn.target is not None:
                targets = [insn.target]
            elif insn.pc_index_base is not None:
                targets = self.pc16_table(insn.pc_index_base)
                self.note_table(insn.pc_index_base, "pc16", targets, insn.pc)
                r.jump_tables.add(insn.pc_index_base)
            elif (
                insn.op & 0x38
            ) == 0x10 and pending:  # (An) after a MOVE d8(PC,Xn) table read
                targets = []
                for esz, base in pending:
                    found = _scan_ptr_jump_table(self.rom, base, esz)
                    if esz == 4:
                        found = [t for t in found if self.routine_start(t)]
                    self.note_table(base, f"ptr{esz * 8}", found, insn.pc)
                    r.jump_tables.add(base)
                    targets.extend(found)
                    own_roots = own_roots or esz == 4
                pending.clear()
            else:
                targets = [
                    t
                    for t in self.computed_targets(insn, regs)
                    if (
                        self.decode(t) is not None
                        if self._checking
                        else self.plausible(t)
                    )
                ]
                if targets:
                    self.note_table(insn.pc, "tracked", targets, insn.pc)
                    r.jump_tables.add(insn.pc)
                    own_roots = self.table_levels(insn, regs) >= 2
                else:
                    r.dynamic_sites.add(insn.pc)
            targets = [t for t in targets if self.in_rom(t)]
            if insn.kind == KIND_CALL:
                regs.clear()
                return [nxt], targets
            if own_roots:
                r.jump_sites.update((insn.pc, t) for t in targets)
                return [], []
            return targets, []
        self.track(insn, regs)
        return [nxt], []

    def walk(self, start: int, limit: int = MAX_ROUTINE_INSNS) -> tuple[Routine, bool]:
        """Decode one routine; (routine, every reachable instruction legal)."""
        r = Routine(start, "")
        work: list[tuple[int, list[tuple[int, int]], dict[int, AVal]]] = [
            (start, [], {})
        ]
        ok = True
        while work:
            pc, pending, regs = work.pop()
            while pc not in r.insns:
                insn = self.decode(pc)
                if insn is None:
                    ok = False
                    break
                r.insns.add(pc)
                if len(r.insns) > limit:
                    return r, False
                intra, calls = self.successors(insn, pending, regs, r)
                r.calls.update(calls)
                r.call_sites.update((pc, t) for t in calls)
                if not intra:
                    break
                for t in intra[1:]:
                    if self.in_rom(t):
                        work.append((t, list(pending), dict(regs)))
                    else:
                        ok = False
                if not self.in_rom(intra[0]):
                    ok = False
                    break
                pc = intra[0]
        return r, ok

    def plausible(self, addr: int) -> bool:
        if not self.in_rom(addr) or self.in_data(addr) or addr in self.rejected:
            return False
        if self.covered[addr] == 2:
            return True
        if self.covered[addr] == 1:
            return False
        self._checking += 1
        try:
            r, ok = self.walk(addr, PLAUSIBLE_INSNS)
        finally:
            self._checking -= 1
        good = ok and all(
            self.decode(t) is not None for t in r.calls | {t for _, t in r.jump_sites}
        )
        if good:
            for pc in r.insns:
                if self.covered[pc] == 1:
                    good = False
                    break
                insn = self.decode(pc)
                assert insn is not None
                n = insn.length
                if any(
                    pc + k < self.size and self.covered[pc + k] == 2
                    for k in range(1, n)
                ):
                    good = False
                    break
        if not good:
            self.rejected.add(addr)
        return good

    def add_root(
        self, addr: int, how: str, caller: int | None, queue: list[int]
    ) -> None:
        if not self.in_rom(addr) or self.in_data(addr):
            return
        r = self.routines.get(addr)
        if r is None:
            r = Routine(addr, how)
            self.routines[addr] = r
            queue.append(addr)
        if caller is not None:
            r.callers.add(caller)

    def mark(self, r: Routine) -> None:
        for pc in r.insns:
            insn = self.decode(pc)
            assert insn is not None
            n = insn.length
            self.code[pc] = n
            self.covered[pc] = 2
            for k in range(1, n):
                if pc + k < self.size and self.covered[pc + k] == 0:
                    self.covered[pc + k] = 1

    def pointer_table(self, base: int) -> list[int]:
        entries: list[int] = []
        a = base
        while a + 4 <= self.size and len(entries) < 1024:
            v = self.rom.u32(a)
            if v is None or v > 0xFFFFFF or not self.in_rom(v):
                break
            entries.append(v)
            a += 4
        return entries if len(entries) >= MIN_POINTER_TABLE else []

    def harvest(self, queue: list[int], seen: set[int]) -> None:
        for pc in sorted(self.code):
            insn = self.decode(pc)
            assert insn is not None
            for _, addr in insn.addresses:
                if addr in seen or not self.in_rom(addr) or self.in_data(addr):
                    continue
                seen.add(addr)
                table = self.pointer_table(addr)
                if table and all(self.plausible(t) for t in table):
                    self.note_table(addr, "ptr32", table, pc)
                    for t in table:
                        self.add_root(t, "pointer", None, queue)
                elif self.plausible(addr):
                    self.add_root(addr, "pointer", None, queue)

    def pointer_runs(self) -> list[tuple[int, list[int]]]:
        """Every run of MIN_POINTER_TABLE or more longwords (on even
        addresses, outside known code) that all point into the cartridge."""
        runs: list[tuple[int, list[int]]] = []
        for phase in (0, 2):
            a = 0x200 + phase
            cur: list[int] = []
            start = a
            while a + 4 <= self.size:
                v = self.rom.u32(a)
                if (
                    v is not None
                    and v <= 0xFFFFFF
                    and self.in_rom(v)
                    and self.covered[a] == 0
                ):
                    if not cur:
                        start = a
                    cur.append(v)
                else:
                    if len(cur) >= MIN_POINTER_TABLE:
                        runs.append((start, cur))
                    cur = []
                a += 4
            if len(cur) >= MIN_POINTER_TABLE:
                runs.append((start, cur))
        return runs

    def after_terminator(self, t: int) -> bool:
        """True when a terminating instruction ends right before t."""
        for back in (2, 4, 6):
            insn = self.decode(t - back) if t - back >= 0x200 else None
            if (
                insn is not None
                and insn.length == back
                and insn.kind in (KIND_RETURN, KIND_JUMP, KIND_STOP)
            ):
                return True
        return False

    def sweep_pointers(self, queue: list[int]) -> None:
        for base, entries in self.pointer_runs():
            good = [
                t
                for t in entries
                if (self.covered[t] == 2 or self.after_terminator(t))
                and self.plausible(t)
            ]
            if good:
                self.note_table(base, "data-ptr32", good, base)
            for t in good:
                self.add_root(t, "data-pointer", None, queue)

    def pointer_clusters(self) -> list[list[tuple[int, int]]]:
        """Longwords outside known code that point into the cartridge, at
        even addresses, grouped while each is within CLUSTER_GAP bytes of
        the previous: the pointer fields of one data record."""
        found: list[tuple[int, int]] = []
        for a in range(0x200, self.size - 3, 2):
            if self.covered[a]:
                continue
            v = self.rom.u32(a)
            if v is not None and v <= 0xFFFFFF and self.in_rom(v):
                found.append((a, v))
        clusters: list[list[tuple[int, int]]] = []
        for a, v in found:
            if (
                clusters
                and a - clusters[-1][-1][0] <= CLUSTER_GAP
                and a - clusters[-1][-1][0] >= 4
            ):
                clusters[-1].append((a, v))
            elif clusters and a - clusters[-1][-1][0] < 4:
                continue  # overlaps the previous pointer
            else:
                clusters.append([(a, v)])
        return [c for c in clusters if len(c) >= 2]

    def sweep_clusters(self, queue: list[int]) -> None:
        for cluster in self.pointer_clusters():
            targets = [v for _, v in cluster]
            if not any(
                self.covered[t] == 2 or self.after_terminator(t) for t in targets
            ):
                continue
            good = [t for t in targets if self.plausible(t)]
            if good:
                self.note_table(cluster[0][0], "record-ptr32", good, cluster[0][0])
            for t in good:
                self.add_root(t, "record-pointer", None, queue)

    def sweep_after_terminators(self, queue: list[int]) -> None:
        """Try the address after each RTS, RTE, RTR, BRA or JMP of known code."""
        for pc, n in sorted(self.code.items()):
            insn = self.decode(pc)
            after = pc + n
            if (
                insn is not None
                and insn.kind in (KIND_RETURN, KIND_JUMP, KIND_STOP)
                and after < self.size
                and self.covered[after] == 0
                and self.plausible(after)
            ):
                self.add_root(after, "after-return", None, queue)

    def build(self, extra: Sequence[int] = ()) -> None:
        queue: list[int] = []
        for i in range(1, 64):
            v = self.rom.u32(i * 4)
            if v is not None:
                self.add_root(v & 0xFFFFFF, "vector", None, queue)
        for e in extra:
            self.add_root(e, "extra", None, queue)
        seen: set[int] = set()
        while True:
            while queue:
                while queue:
                    start = queue.pop()
                    r = self.routines[start]
                    walked, _ = self.walk(start)
                    r.insns, r.calls = walked.insns, walked.calls
                    r.jump_tables, r.dynamic_sites = (
                        walked.jump_tables,
                        walked.dynamic_sites,
                    )
                    self.mark(r)
                    for site, t in sorted(walked.call_sites):
                        self.add_root(t, "call", site, queue)
                    for site, t in sorted(walked.jump_sites):
                        self.add_root(t, "jump-table", site, queue)
                self.harvest(queue, seen)
            if not self.sweep:
                break
            self.sweep_pointers(queue)
            if not queue:
                self.sweep_after_terminators(queue)
            if not queue:
                self.sweep_clusters(queue)
            if not queue:
                break

    def ranges(self, pcs: Iterable[int]) -> list[tuple[int, int, str]]:
        """Contiguous runs of instructions: (start, end, lengths), lengths
        one digit per instruction in order (its byte length / 2)."""
        out: list[list[Any]] = []
        for pc in sorted(pcs):
            n = self.code[pc]
            if out and pc == out[-1][1]:
                out[-1][1] = pc + n
                out[-1][2].append(str(n // 2))
            else:
                out.append([pc, pc + n, [str(n // 2)]])
        return [(a, b, "".join(lens)) for a, b, lens in out]

    def manifest(self) -> dict[str, Any]:
        routines = []
        for start in sorted(self.routines):
            r = self.routines[start]
            rng = self.ranges(r.insns)
            routines.append(
                {
                    "start": f"{start:06X}",
                    "end": f"{max(e for _, e, _ in rng):06X}"
                    if rng
                    else f"{start:06X}",
                    "how": r.how,
                    "insns": len(r.insns),
                    "ranges": [[f"{a:06X}", f"{b:06X}", lens] for a, b, lens in rng],
                    "callers": [f"{c:06X}" for c in sorted(r.callers)],
                    "jump_tables": [f"{t:06X}" for t in sorted(r.jump_tables)],
                    "dynamic_sites": [f"{s:06X}" for s in sorted(r.dynamic_sites)],
                }
            )
        return {
            "game": self.game,
            "rom_sha256": hashlib.sha256(self.data).hexdigest(),
            "routine_count": len(routines),
            "instruction_count": len(self.code),
            "code_bytes": sum(self.code.values()),
            "by_how": {
                h: sum(1 for r in self.routines.values() if r.how == h)
                for h in sorted({r.how for r in self.routines.values()})
            },
            "address_constants_not_code": len(self.rejected),
            "dynamic_sites": sum(len(r.dynamic_sites) for r in self.routines.values()),
            "tables": [
                {
                    "base": f"{b:06X}",
                    "kind": t["kind"],
                    "entries": [f"{e:06X}" for e in sorted(t["entries"])],
                    "sites": [f"{s:06X}" for s in sorted(t["sites"])],
                }
                for b, t in sorted(self.tables.items())
            ],
            "routines": routines,
        }


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("rom", type=Path)
    ap.add_argument("out", type=Path)
    ap.add_argument("--game", default="sor2")
    ap.add_argument(
        "--extra", default="", help="comma-separated hex entries to add as roots"
    )
    args = ap.parse_args(argv)
    g = Graph(args.rom.read_bytes(), args.game)
    g.build([int(x, 16) for x in args.extra.split(",") if x])
    m = g.manifest()
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(m, indent=1) + "\n")
    print(
        f"{m['routine_count']} routines ({m['by_how']}), "
        f"{m['instruction_count']:,} instructions, "
        f"{m['code_bytes']:,} B of code, {len(m['tables'])} tables, "
        f"{m['dynamic_sites']} computed jumps/calls, "
        f"{m['address_constants_not_code']} address constants not code"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
