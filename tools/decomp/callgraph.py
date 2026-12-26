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
   A word table read through an address register loaded with its address
   (*SoR1*: ``LEA t,A1`` / ``MOVE.W (A1,D0.W),D0``) is followed too, also when
   the caller passes it to a shared dispatcher (``$00B186``, ``$012B3C``).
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

**Strict rules** (every game but *SoR1* and *SoR2*, whose manifests were pinned
before them). An inline table ends where the walk has already found code. A
slot that leads to no code is unused, also in front of the first used one. A
longword table read serves only the jump through the register it loaded. A
two-level table (``nested_table``) is followed. Every entry of a longword table
that a jump reads is code (``long_table``). A cluster of step 7 counts only
when at least half of its longwords lead right after an ending
instruction: pairs of numbers look like pointers one at a time, not together. A
table that code reads is not code: an address that an instruction reads or writes,
stores as a number, or puts in a register that the code after it, or a routine it
calls, reads through (``names_data``), and what lies before a table that is read
backwards (``before_data_end``). A pointer makes a routine only where one can
start (``starts``). *SoR3*'s pointers are read from its program and tables
only (``POINTER_REGIONS``).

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
from collections import deque
from collections.abc import Iterable, Sequence
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

from tools.decomp.m68k_decode import (
    KIND_BRANCH,
    KIND_CALL,
    KIND_JUMP,
    KIND_PLAIN,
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
# Ranges whose longwords are read as pointers to code, per game (default: all).
# SoR3's program and its tables end at $04D400; what follows is art, maps and the
# Z80's data (M4.1b), and among 2.8 MB of those thousands of longwords point into
# the program by chance.
POINTER_REGIONS: dict[str, tuple[int, int]] = {"sor3": (0x000200, 0x04D400)}

MAX_TABLE = 256
MAX_UNUSED_SLOTS = 8
MAX_NAMED_WALK = 2000
# Table entries whose reader adds $10000 (BSET #16 at $00AE26): the last kinds of
# SoR1's objects. $90-$95 are unused.
BANKED = {"sor1": range(0x00B236 + 2 * 0x96, 0x00B236 + 2 * 0x9A, 2)}
MAX_DISPATCHER_INSNS = 12

# An address register's value along one straight-line path: ("const", set of
# addresses), ("ptrs", set of addresses read from longword pointer tables,
# whose ends are not known, so an entry must also look like a routine
# start), ("indexed", set of table bases: address = base + unknown index),
# or absent when unknown. The third field counts the indexed table reads
# that made the value (a self-relative word table or a longword pointer
# table read at base + index): 2 or more is a table picked from a table.
# Keys 0-7 are A0-A7. Key 8+n is Dn right after ``MOVE.W d8(An,Xn),Dn`` from a
# word table at a known An: ("word", the first entries' addresses, 0). Key
# 16+n is a constant in Dn's high word, set by MOVEQ and SWAP: ("moveq" before
# the SWAP, "high" after, the value, 0).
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


def through(insn: Insn, reg: int) -> int:
    """The addressing mode (2-6) by which the instruction reads or writes memory
    through A<reg>, or 0."""
    op, hi = insn.op, insn.op >> 12
    mode = op >> 3 & 7
    if hi in (6, 7) or op & 0xF1C0 == 0x41C0 or op & 0xFFC0 == 0x4840:
        return 0  # Bcc, MOVEQ; LEA and PEA only make an address
    if 2 <= mode <= 6 and op & 7 == reg and (hi != 0xE or op & 0xC0 == 0xC0):
        return mode
    to = op >> 6 & 7
    return to if hi in (1, 2, 3) and 2 <= to <= 6 and op >> 9 & 7 == reg else 0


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
        self.pointers_in = POINTER_REGIONS.get(game, (0x200, len(rom)))
        self._decoded: dict[int, Insn | None] = {}
        self.routines: dict[int, Routine] = {}
        self.code: dict[int, int] = {}  # instruction start -> length
        self.covered = bytearray(len(rom))  # 2 at an instruction start, 1 inside one
        self.tables: dict[int, dict[str, Any]] = {}
        self.rejected: set[int] = set()
        self._checking = 0  # inside a plausibility walk
        self.sweep = True  # step 5: pointer runs in data
        self.dispatcher: dict[int, bool] = {}
        self.known: set[int] = set()  # code the current walk reached
        self.data_bases: set[int] = set()  # tables that code reads: not code
        self.data_ends: set[int] = set()  # where a table read backwards ends
        self.read_into: dict[tuple[int, int], int] = {}  # table read -> its An
        # Stricter rules, from SoR3 on (the manifests of SoR1 and SoR2 are pinned
        # from before them): a table ends where the walk already found code; an
        # entry that is not sound code is an unused slot; a longword table read
        # serves only a jump through the register it loaded; and a pointer in data
        # or in an operand makes a routine only where one can start (``starts``),
        # not in the middle of known code.
        self.strict = game not in ("sor1", "sor2")

    def decode(self, pc: int) -> Insn | None:
        if pc not in self._decoded:
            ok = self.in_rom(pc) and not self.in_data(pc)
            self._decoded[pc] = decode(self.data, pc) if ok else None
        return self._decoded[pc]

    def in_data(self, addr: int) -> bool:
        return any(a <= addr < b for a, b in self.data_regions)

    def in_rom(self, addr: int) -> bool:
        return 0x200 <= addr < self.size and (addr & 1) == 0

    def met(self, addr: int) -> bool:
        return self.strict and addr in self.known

    def starts(self, t: int, alone: bool = False) -> bool:
        """Strict: t is not the middle of known code. ``alone``: no table names
        it, so an ending instruction must also come right before it. (SoR3's
        sound code, beyond its pointers, is reached by calls.)"""
        return not self.strict or (
            t < self.pointers_in[1]
            and t not in self.data_bases
            and not self.before_data_end(t)
            and (self.after_terminator(t) or (not alone and self.covered[t] != 2))
        )

    def before_data_end(self, t: int) -> bool:
        """The bytes at t run, read as code, into the end of a table."""
        while not self.covered[t] and (insn := self.decode(t)) is not None:
            if insn.kind in (KIND_RETURN, KIND_JUMP, KIND_STOP):
                return False
            t += insn.length
            if t in self.data_ends:
                return True
        return False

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
            self.data_bases.add(base)
            bound = None
            e = base
            for _ in range(MAX_TABLE):
                w = self.rom.u16(e)
                if w is None or (bound is not None and e >= bound) or self.met(e):
                    break
                t = (e + _s16(w)) & 0xFFFFFF
                if self.strict and bound is not None and not self.rom.u16(t):
                    e += 2  # an unused slot: a zero word, or one leading to it
                    continue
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
            if self.met(e):
                break
            t = (base + _s16(w)) & 0xFFFFFF
            if not self.in_rom(t) or self.decode(t) is None:
                break
            out.append(t)
            if t > base:
                bound = t if bound is None else min(bound, t)
            e += 2
        return out

    def first_slot(self, base: int) -> int:
        """The first entry of a longword table: the slots before it, which no
        object kind uses, may lie over the code or data in front."""
        for e in range(base, base + 4 * MAX_UNUSED_SLOTS, 4):
            if self.sound(self.rom.u32(e) or 0):
                return e
        return base

    def long_table(self, base: int) -> list[int]:
        """A longword table that a jump reads: every entry is code. It ends at the
        lowest of its targets above it or at the first entry that is no code; a zero
        before a target above it is an unused slot."""
        out: list[int] = []
        bound = self.size
        for e in range(base, base + 4 * MAX_TABLE, 4):
            t = self.rom.u32(e)
            if t is None or e >= bound:
                break
            if t == 0 and bound < self.size:
                continue
            if not self.sound(t):
                break
            out.append(t)
            if t > base:
                bound = min(bound, t)
        return out

    def nested_table(self, base: int) -> list[int]:
        """SoR3's stage x section jumps: ``MOVE.W t(PC,D0.W),D0`` / ``LEA
        t(PC,D0.W),A1`` / ``ADDA.W 0(A1,D0.W),A1`` / ``JMP (A1)`` or, at $002A00,
        ``MOVE.W 0(A1,D0.W),D0`` / ``JMP 0(A1,D0.W)``. The words at t lead to one
        word table each, whose words lead from it to the code; a zero is unused."""
        inner: set[int] = set()
        e = base
        while e < min(inner, default=self.size) and (w := self.rom.u16(e)):
            inner.add(base + w)
            e += 2
        out: set[int] = set()
        for b, after in zip(sorted(inner), [*sorted(inner)[1:], None], strict=True):
            e = b
            while (after is None or e < after) and e < min(out, default=self.size):
                w = self.rom.u16(e) or 0
                t = b + _s16(w)
                if w and self.sound(t):
                    out.add(t)
                e += 2
        self.data_bases.add(base)
        return sorted(out)

    def sound(self, t: int) -> bool:
        """Straight-line code at t to its first jump or return: it decodes, stays
        in the cartridge, and does not start inside a known instruction."""
        if t & 1 or self.in_data(t) or self.covered[t : t + 1] == b"\x01":
            return False
        for _ in range(MAX_ROUTINE_INSNS):
            insn = self.decode(t) if self.in_rom(t) else None
            if insn is None or (
                insn.target is not None and not self.in_rom(insn.target)
            ):
                return False
            if insn.kind in (KIND_JUMP, KIND_RETURN, KIND_STOP):
                return True
            t += insn.length
        return False

    def word_table(
        self, tables: Iterable[int], bases: Iterable[int], signed: bool = True
    ) -> set[int]:
        """Entries base + s16(word) of the word tables at `tables`, each stopping
        before the lowest target above it (code follows its table); a zero word
        is an unused slot. Unsigned:
        MOVEA.L of a Dn whose high word (`bases`) was set before the read."""
        out: set[int] = set()
        for table in tables:
            for base in bases:
                bound = None
                for e in range(table, table + 2 * MAX_TABLE, 2):
                    w = self.rom.u16(e)
                    if w is None or (bound is not None and e >= bound) or self.met(e):
                        break
                    if w == 0:
                        if bound is None:
                            break  # nothing says where this table ends
                        continue  # an unused slot (SoR1's player states, $001CE2)
                    t = (base + (_s16(w) if signed else w)) & 0xFFFFFF
                    if e in BANKED.get(self.game, ()):
                        t += 0x10000
                    if not self.sound(t):
                        if e == table:
                            continue  # slot 0 unused (SoR1's objects, $00B236)
                        break
                    out.add(t)
                    if t > table:
                        bound = t if bound is None else min(bound, t)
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
            elif mode == 0 and 8 + reg in regs:  # the word is the address
                high = regs.get(16 + reg, ("", frozenset({0}), 0))
                bank = high[1] if high[0] == "high" else {0}
                words = self.word_table(regs[8 + reg][1], bank, signed=False)
                val = ("const", frozenset(words), 0)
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
            elif mode == 0 and an in regs and 8 + reg in regs:
                val = (
                    "const",
                    frozenset(self.word_table(regs[8 + reg][1], regs[an][1])),
                    0,
                )
            elif (
                (op & 0x0100) == 0
                and mode == 6
                and ext is not None
                and all(regs.get(k, ("",))[0] == "const" for k in (an, reg))
            ):
                first = {x + max(_s8(ext & 0xFF), 0) for x in regs[reg][1]}
                val = ("const", frozenset(self.word_table(first, regs[an][1])), 0)
            elif mode == 0 and an in regs:
                val = ("indexed", regs[an][1], regs[an][2])
        read = None
        if (
            (op & 0xF1F8) == 0x3030  # MOVE.W d8(An,Xn),Dn
            and ext is not None
            and regs.get(reg, ("",))[0] == "const"
        ):
            read = {x + max(_s8(ext & 0xFF), 0) for x in regs[reg][1]}
        if (op & 0xFFF8) != 0x48C0:  # EXT.L keeps the word
            for k in range(8, 16):
                regs.pop(k, None)
        if read:
            regs[8 + an] = ("word", frozenset(read), 0)
        if (op & 0xF180) == 0x7000:  # MOVEQ #0-127,Dn
            regs[16 + an] = ("moveq", frozenset({op & 0x7F}), 0)
        elif (op & 0xFFF8) == 0x4840 and 16 + reg in regs:  # SWAP Dn
            kind, xs, _ = regs.pop(16 + reg)
            if kind == "moveq":
                regs[16 + reg] = ("high", frozenset(x << 16 for x in xs), 0)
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
        if mode == 6 and regs.get(reg, ("",))[0] == "const":  # d8(An,Dn.W)
            ext = self.rom.u16(insn.pc + 2) or 0
            word = regs.get(8 + ((ext >> 12) & 7))
            if word is None or ext & 0x8000:
                return []
            return sorted(
                self.word_table(word[1], {x + _s8(ext & 0xFF) for x in regs[reg][1]})
            )
        if self.strict and mode == 6 and regs.get(reg, ("",))[0] == "indexed":
            return [t for base in regs[reg][1] for t in self.nested_table(base)]
        if mode not in (2, 5) or reg not in regs:
            return []
        kind, xs, _ = regs[reg]
        d = _s16(self.rom.u16(insn.pc + 2) or 0) if mode == 5 else 0
        if kind == "ptrs":
            return sorted(
                t for t in ((x + d) & 0xFFFFFF for x in xs) if self.routine_start(t)
            )
        if kind == "const":
            found = sorted((x + d) & 0xFFFFFF for x in xs)
            return [t for t in found if not self.strict or self.sound(t)]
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
            into = (insn.op >> 9) & 7 if (insn.op >> 6) & 7 == 1 else -1
            self.read_into[insn.pc_index_read] = into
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
                jumps = self.branch_table({insn.pc_index_base})
                targets = (  # a table of BRA/JMP instructions, or of offsets
                    sorted(jumps)
                    if len(jumps) > 1
                    else self.pc16_table(insn.pc_index_base)
                )
                self.note_table(insn.pc_index_base, "pc16", targets, insn.pc)
                pending.clear()  # the index read before it belongs to this jump
                r.jump_tables.add(insn.pc_index_base)
            elif (
                insn.op & 0x38
            ) == 0x10 and pending:  # (An) after a MOVE d8(PC,Xn) table read
                targets = []
                reg = insn.op & 7
                nested = self.rom.u16(insn.pc - 4) == 0xD0F0 | reg << 9 | reg
                for esz, base in pending:
                    if self.strict and (nested or self.read_into[esz, base] != reg):
                        if nested and esz == 2:
                            found = self.nested_table(base)
                            self.note_table(base, "nested16", found, insn.pc)
                            r.jump_tables.add(base)
                            targets.extend(found)
                        continue
                    if self.strict:
                        base = self.first_slot(base)
                    if self.strict and esz == 4:
                        found = self.long_table(base)
                    else:
                        found = _scan_ptr_jump_table(self.rom, base, esz)
                        if esz == 4:
                            found = [t for t in found if self.routine_start(t)]
                    self.note_table(base, f"ptr{esz * 8}", found, insn.pc)
                    r.jump_tables.add(base)
                    targets.extend(found)
                    own_roots = own_roots or esz == 4
                pending.clear()
                if self.strict and not targets:
                    r.dynamic_sites.add(insn.pc)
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
            if insn.target is not None and targets:
                targets += self.passed_table(insn, regs)
            if insn.kind == KIND_CALL:
                regs.clear()
                return [nxt], targets
            if own_roots:
                r.jump_sites.update((insn.pc, t) for t in targets)
                return [], []
            return targets, []
        self.track(insn, regs)
        if any(8 <= k < 16 for k in regs):
            pending.clear()  # a word table read through An is the newer one
        return [nxt], []

    def passed_table(self, insn: Insn, regs: dict[int, AVal]) -> list[int]:
        """Handlers a shared dispatcher jumps to through a table passed in An
        (SoR1: ``LEA table,A1`` / ``JSR $00B186``). Also for a JMP to one: the
        walk enters it once per routine, with the first table only."""
        assert insn.target is not None
        passed = {k: v for k, v in regs.items() if k < 8 and v[0] == "const"}
        if not passed:
            return []
        if insn.target not in self.dispatcher:
            self.dispatcher[insn.target] = False  # a dispatcher calls nothing
            bare, ok = self.walk(insn.target, MAX_DISPATCHER_INSNS)
            self.dispatcher[insn.target] = (
                ok and not bare.calls and len(bare.dynamic_sites) == 1
            )
        if not self.dispatcher[insn.target]:
            return []
        out: list[int] = []
        pc, here = insn.target, dict(passed)
        for _ in range(MAX_DISPATCHER_INSNS):
            step = self.decode(pc)
            if step is None or (step.kind == KIND_JUMP and step.target is None):
                if step is not None:
                    out = self.computed_targets(step, here)
                break
            self.track(step, here)
            pc = step.target if step.target is not None else pc + step.length
        found = [t for t in out if self.plausible(t)]
        if found:
            self.note_table(insn.pc, "passed", found, insn.pc)
        return found

    def walk(self, start: int, limit: int = MAX_ROUTINE_INSNS) -> tuple[Routine, bool]:
        """Decode one routine; (routine, every reachable instruction legal)."""
        outer, self.known = self.known, {start}
        try:
            return self._walk(start, limit)
        finally:
            self.known = outer

    def _walk(self, start: int, limit: int) -> tuple[Routine, bool]:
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
                self.known.add(pc)
                if insn.op & 0x3F == 0x3B and insn.kind == KIND_PLAIN:
                    ext = self.rom.u16(pc + 2) or 0  # <op> t(PC,Xn): t is a table
                    self.data_bases.add(pc + 2 + _s8(ext & 0xFF))
                if insn.kind == KIND_BRANCH and insn.target is not None:
                    self.known.add(insn.target)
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
            # A routine may branch into its own instruction and run both
            # readings (SoR1 $00238C); only other code's readings conflict.
            inside = {
                pc + k
                for pc in r.insns
                if (own := self.decode(pc)) is not None
                for k in range(1, own.length)
            }
            for pc in r.insns:
                if self.covered[pc] == 1 and pc not in inside:
                    good = False
                    break
                insn = self.decode(pc)
                assert insn is not None
                n = insn.length
                if any(
                    pc + k < self.size
                    and self.covered[pc + k] == 2
                    and pc + k not in r.insns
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

    def names_data(self, pc: int, addr: int) -> str:
        """ "base": the instruction at pc reads or writes addr, stores it as a
        number (*SoR3* keeps no address of code so), or puts it in an address
        register through which the code after it, or a routine that it calls, reads
        or writes before the register gets another value. "end": that code reads
        backwards from addr. "code": it jumps there. Else ""."""
        insn = self.decode(pc)
        if insn is None or insn.kind != KIND_PLAIN:
            return ""
        op = insn.op
        if op & 0xF1C0 != 0x41C0 and op & 0xF1FF != 0x207C:  # LEA t,An; MOVEA.L #t,An
            if ("imm32", addr) in insn.addresses:  # MOVE.L #t,Dn is any number
                return "base" if op & 0xF03F == 0x203C and op & 0x1C0 else ""
            return "" if op & 0xFFC0 == 0x4840 else "base"  # PEA
        reg = op >> 9 & 7
        work, seen = deque([pc + insn.length]), set[int]()
        while work and len(seen) < MAX_NAMED_WALK:
            at = work.popleft()
            if at in seen or (step := self.decode(at)) is None:
                continue
            seen.add(at)
            if step.kind == KIND_PLAIN and (mode := through(step, reg)):
                return "end" if mode == 4 else "base"
            if step.op & 0xFFBF == 0x4E90 | reg:  # JSR (An), JMP (An)
                return "code"
            runs_on = step.kind in (KIND_PLAIN, KIND_CALL, KIND_BRANCH)
            if runs_on and reg not in areg_writes(step):
                work.append(at + step.length)
            if step.target is not None:
                work.append(step.target)
        return ""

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
                what = self.names_data(pc, addr) if self.strict else ""
                if what == "base":
                    self.data_bases.add(addr)
                if what == "end":
                    self.data_ends.add(addr)
                seen.add(addr)
                table = self.pointer_table(addr)
                if table and all(self.starts(t) and self.plausible(t) for t in table):
                    self.note_table(addr, "ptr32", table, pc)
                    for t in table:
                        self.add_root(t, "pointer", None, queue)
                elif self.starts(addr, alone=what != "code") and self.plausible(addr):
                    self.add_root(addr, "pointer", None, queue)

    def pointer_runs(self) -> list[tuple[int, list[int]]]:
        """Every run of MIN_POINTER_TABLE or more longwords (on even
        addresses, outside known code) that all point into the cartridge."""
        runs: list[tuple[int, list[int]]] = []
        first, end = self.pointers_in
        for phase in (0, 2):
            a = first + phase
            cur: list[int] = []
            start = a
            while a + 4 <= end:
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
                and self.starts(t)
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
        first, end = self.pointers_in
        for a in range(first, end - 3, 2):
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
            known = [self.after_terminator(t) for t in targets]
            if self.strict:  # numbers can look like a pointer or two, not like most
                enough = 2 * sum(known) >= len(known)
            else:
                enough = any(known) or any(self.covered[t] == 2 for t in targets)
            if not enough:
                continue
            good = [t for t in targets if self.starts(t) and self.plausible(t)]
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
                and self.starts(after)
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
