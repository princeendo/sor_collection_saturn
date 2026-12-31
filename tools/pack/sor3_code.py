"""M4.1e: what *SoR3*'s program can ask for, read in its code, by place in the game.

The recorded runs show what a place used; this shows what else its code names. The call
graph (tools/decomp/callgraph.py) is walked from the 38 modes' routines, the routines of
each section and the routine of each kind of object, and stops where one of these
starts another. So each instruction has the modes, sections and kinds that can run it.
Two things follow: which kind can turn into or make which (every constant that is
written to an object's kind, spread()), and every constant address of data with the
places that can name it (named()). Limits: a branch's condition is not read, so a place
may never do what it is said to; an address that is computed from numbers in work RAM is
not seen beyond its table.
"""

from __future__ import annotations

from collections import defaultdict
from collections.abc import Iterable, Mapping
from dataclasses import dataclass
from functools import cached_property
from typing import Any

from tools.decomp.callgraph import Graph
from tools.decomp.m68k_decode import KIND_BRANCH, KIND_CALL, Insn

PROGRAM = 0x50000  # code and its tables lie below
SOUND = 0x1A8000, 0x200000
KIND, NAME = 0x0C, 0x1F  # fields of an object: its kind (word), its name (byte)
FIRST_KIND, LAST_KIND = 0x0E, 0x136  # the players' lie before; a long each, by kind * 2
# The modes in which a section is played: its own two, a demo's and a battle's.
PLAY = 0x0C, 0x0E, 0x30, 0x32, 0x48, 0x4A
MODES = 38
# A talk's number ($FF884A) by section: the code jumps by it, so that a section's walk
# takes its own talks only. 5.0 has one of two; 6.4 and 7.3 count on.
TALKS = {"5.7": (1,), "1.2": (2,), "5.0": (3, 4), "6.4": (5, 6, 7), "4.7": (8,)}
TALKS["7.3"] = 9, 10
TALK = bytes.fromhex("FF884A")
DOUBLED = {bytes.fromhex(x) for x in ("D040D040", "D241D241")}  # ADD.W Dn,Dn twice
# Written by code that every section can run, but only with a flag ($FF8820) that only
# sections 6.0 and 7.0 set.
NOT_MADE = {0x68}
# The one kind that makes others by numbers from a table of its own ($03E7BC,
# Japan $03FA0C).
FROM_TABLE = {0xDC: {0xD2, 0xD6}}
LEA, MOVEA, MOVE_D = 0x41F9, 0x207C, 0x203C  # LEA x.L,An; MOVEA.L #,An; MOVE.L #,Dn


# Why a place's pack lacks what code names that the place can run, as far as this file
# sees (a condition, an index), and the places that must have it. The tool stops at any
# other, and if one of these places lacks it.
NUMBER = "a number, not an address"
BASE = "the base of a table whose first entry nothing asks for"
LAST = "read in a stage's last section only"
OTHERS = "read by a talk's number: each talk has one place, and that has it"
ALONE = "read in section 4.0 only (the code compares the section's number)"
NOBODY = "in code that nothing calls"
ATTRACT = "in the part of the attract mode that the interrupt runs; mode $04 has it"
ARENA = "asked for before a battle; its ten arenas have it"
DEMO = "asked for before a demo; the demos have it"
NEXT = "asked for in the frame that changes to mode $1C, which has it"
TEXT = "asked for by the interrupt, by one line of a text of mode $3A, which has it"
STEP = "of a step that the attract mode never takes"
NOWHERE = {NUMBER, NOBODY, STEP}  # so it may be in no place at all
ENDS = "0.2 1.2 2.2 3.2 4.7 5.7 6.4 7.3"
ARENAS = "0.2 1.1 2.0 3.0 5.1 5.2 5.3 5.4 6.1 6.2"
SIX = "demo 0.0,demo 0.2,demo 1.1,demo 1.2,demo 2.1,demo 4.0"
Reason = tuple[str, tuple[str, ...]]


def why(reason: str, places: str, *addresses: int) -> dict[int, Reason]:
    having = places.split("," if "," in places or "mode" in places else None)
    return dict.fromkeys(addresses, (reason, tuple(having)))


LACKING = {
    "us": {
        **why(NUMBER, "", 0xF0000, 0xF4236, 0x100000, 0x200000),
        **why(BASE, "", 0x22A800, 0x23CC62, 0x23EBC2, 0x24A96C, 0x24B5B2),
        **why(LAST, ENDS, 0x23E2DE, 0x23E4EE),
        **why(OTHERS, "1.2", 0x28C250, 0x28C2C8),
        **why(OTHERS, "5.7", 0x2B8A10, 0x2B8A12, 0x2B8AE0, 0x2C03C8),
        **why(OTHERS, "6.4", 0x2C2BB4, 0x2C2BBE, 0x2C2D34, 0x2C4D96, 0x2C95D4),
        **why(OTHERS, "6.4", 0x2C95D6, 0x2C95D8, 0x2C95DC, 0x2C95DE, 0x2CECAA),
        **why(OTHERS, " ".join(TALKS), 0x251C64),
        **why(ALONE, "4.0", 0x2AFA3A, 0x2AFAAA, 0x2AFCBA),
        **why(NOBODY, "", 0x2E0022, 0x2E2F58, 0x245ED6, 0x245ED8, 0x24AD08),
        **why(ARENA, ARENAS, 0x23B080, 0x23B1C4, 0x23ACC8, 0x23AB60, 0x23AEF0),
        **why(DEMO, SIX, 0x2FFEB4),
        **why(NEXT, "mode 1C", 0x23A3F2),
        **why(TEXT, "mode 38", 0x277666),
    },
    "jp": {
        **why(NUMBER, "", 0xF0000, 0xF4236, 0x100000, 0x200000, 0x242322),
        **why(BASE, "", 0x22A800, 0x23C9AC, 0x23E976, 0x24AB66, 0x24F2E0),
        **why(LAST, ENDS, 0x23E028, 0x23E27A),
        **why(OTHERS, "1.2", 0x28C490, 0x28C508),
        **why(OTHERS, "5.7", 0x2B8D16, 0x2B8D18, 0x2B8DE6, 0x2C06CE),
        **why(OTHERS, "6.4", 0x2C5BFC, 0x2C5C06, 0x2C5D7C, 0x2C7DDE, 0x2CC61C),
        **why(OTHERS, "6.4", 0x2CC61E, 0x2CC620, 0x2CC624, 0x2CC626, 0x2D1CF2),
        **why(OTHERS, " ".join(TALKS), 0x255612),
        **why(ALONE, "4.0", 0x2AFC7A, 0x2AFCEA, 0x2AFEFA),
        **why(ARENA, ARENAS, 0x23ADD8, 0x23AF1C, 0x23AA20, 0x23A8B8, 0x23AC48),
        **why(ATTRACT, "mode 04", 0x2F2C02, 0x2F46CC, 0x2F5C54, 0x2F1F8E),
        **why(ATTRACT, "mode 04", 0x2F0000, 0x2F18D8, 0x2F2276),
        **why(DEMO, SIX, 0x2FFEB4),
        **why(TEXT, "mode 38", 0x27AE52),
        **why(STEP, "", 0x2F74E2),
    },
}
LACKING["eu"] = LACKING["us"]


def word(rom: bytes, at: int) -> int:
    return int.from_bytes(rom[at : at + 2], "big")


def long(rom: bytes, at: int) -> int:
    return int.from_bytes(rom[at : at + 4], "big")


def signed(value: int) -> int:
    return (value ^ 0x8000) - 0x8000


def jumps(rom: bytes, at: int) -> list[int]:
    """A table of JMP x.L, or of BRA.W."""
    out = []
    while word(rom, at) == 0x4EF9:
        out.append(long(rom, at + 2))
        at += 6
    while not out or word(rom, at) == 0x6000:
        if word(rom, at) != 0x6000:
            break
        out.append(at + 2 + signed(word(rom, at + 2)))
        at += 4
    return out


@dataclass
class Code:
    """The instructions, and who can run each: sets of their addresses."""

    rom: bytes
    insns: dict[int, Insn]
    kinds: dict[int, set[int]]
    sections: dict[str, set[int]]
    modes: dict[int, set[int]]

    @cached_property
    def common(self) -> set[int]:
        """What every section can run: the modes of play, without what only sections'
        and kinds' own routines run; and what the graph reaches from none of these."""
        of_play = set().union(*(self.modes[m] for m in PLAY))
        every = (*self.modes.values(), *self.kinds.values(), *self.sections.values())
        return of_play | (set(self.insns) - set().union(*every))


def by_talks(rom: bytes, tables: Mapping[int, Any]) -> set[int]:
    """The jump tables that are used by a talk's number."""
    return {
        t
        for t, x in tables.items()
        for site in x["sites"]
        if TALK in rom[site - 16 : site] and rom[site - 4 : site] in DOUBLED
    }


def of_talks(
    rom: bytes, graph: Graph, at: int, r: Any, numbers: tuple[int, ...]
) -> tuple[set[int], Any]:
    """The part of a routine that these talks run, and the routines that calls and
    jumps lead to from there. Its jumps by a talk's number stay within it."""
    tables = graph.tables
    by_talk = by_talks(rom, {t: tables[t] for t in r.jump_tables})
    if not (numbers and by_talk):
        return r.insns, r.calls
    site = {x: t for t in r.jump_tables for x in tables[t]["sites"]}
    part: set[int] = set()
    calls, queue = set(), [at]
    while queue:
        pc = queue.pop()
        if pc in part:
            continue
        if pc not in r.insns:
            calls.add(pc)
            continue
        part.add(pc)
        insn = graph.decode(pc)
        assert insn is not None
        if insn.falls_through:
            queue.append(pc + insn.length)
        if insn.target is not None:
            (calls.add if insn.kind == KIND_CALL else queue.append)(insn.target)
        if site.get(pc) in by_talk:
            own = jumps(rom, site[pc])
            queue += [own[n] for n in numbers if n < len(own)]
        elif pc in site:
            queue += tables[site[pc]]["entries"]
    return part, calls


def read(rom: bytes) -> Code:
    """The three tables are found by the code that jumps through them."""
    # ADD.W D0,D0; LEA table.L,A1; MOVEA.L 0(A1,D0.W),A1; JSR (A1)
    first = rom.index(bytes.fromhex("D04043F9"))
    while rom[first + 8 : first + 14] != bytes.fromhex("227100004E91"):
        first = rom.index(bytes.fromhex("D04043F9"), first + 2)
    table = long(rom, first + 4)
    routine = {
        k: at
        for k in range(FIRST_KIND, LAST_KIND + 2, 2)
        if (at := long(rom, table + 2 * k))
    }
    graph = Graph(rom, "sor3")
    graph.build(sorted(set(routine.values())))
    tables = graph.tables
    # Two tables with a jump for each stage, to a table with one for each section.
    by_stage: list[list[list[int]]] = []
    stop: set[int] = set()
    owner = defaultdict(set)
    for start, r in graph.routines.items():
        for pc in r.insns:
            owner[pc].add(start)
    for t in sorted(tables):
        stages = jumps(rom, t)
        if len(stages) != 8 or word(rom, t) != 0x4EF9:
            continue
        inner = [
            [own for u in tables if at < u < at + 40 and len(own := jumps(rom, u)) == 8]
            for at in stages
        ]
        if all(len(x) == 1 for x in inner):
            by_stage.append([x[0] for x in inner])
            stop |= {r for site in tables[t]["sites"] for r in owner[site]}
    modes = [
        t
        for t in tables
        if t < 0x2000
        and tables[t]["kind"] == "ptr32"
        and len(tables[t]["entries"]) > 12
    ]
    if len(by_stage) != 2 or len(modes) != 1:
        raise SystemExit("the tables of the sections or of the modes were not found")
    stop |= {r for site in tables[modes[0]]["sites"] for r in owner[site]} | {0x200}
    starts = set(routine.values())
    stop |= {
        r
        for r, x in graph.routines.items()
        if any(len({*tables[t]["entries"]} & starts) > 3 for t in x.jump_tables)
    }

    by_talk = by_talks(rom, tables)

    def reached(start: int, numbers: tuple[int, ...] = ()) -> set[int]:
        insns: set[int] = set()
        seen, queue = {start}, [start]
        while queue:
            at = queue.pop()
            # A section's part is no routine of its own in the graph.
            r = graph.routines.get(at) or graph.walk(at)[0]
            part, calls = of_talks(rom, graph, at, r, numbers)
            insns |= part
            to = set(calls)
            for t in r.jump_tables - by_talk:
                to |= tables[t]["entries"]
            new = to - seen - stop
            seen |= new
            queue += new
        return insns

    insns = {pc: x for pc in graph.code if (x := graph.decode(pc)) is not None}
    return Code(
        rom,
        insns,
        {k: reached(at) for k, at in routine.items()},
        {
            f"{i}.{j}": set().union(
                *(reached(x[i][j], TALKS.get(f"{i}.{j}", ())) for x in by_stage)
            )
            for i in range(8)
            for j in range(8)
        },
        {2 * i: reached(long(rom, modes[0] + 4 * i)) for i in range(MODES)},
    )


def constants(code: Code, field: int) -> dict[int, int]:
    """Every MOVE of a constant to this field of an object: where, and the constant."""
    # MOVE.W #,d(An) for the kind, MOVE.B #,d(An) for the name
    move = 0x317C if field == KIND else 0x117C
    return {
        pc: word(code.rom, pc + 2)
        for pc, x in code.insns.items()
        if x.op & 0xF1FF == move and word(code.rom, pc + 4) == field
    }


def of_screens(code: Code) -> set[int]:
    """Kinds that other modes make. An object can stay when a battle or the next stage
    begins, or come when a section is over."""
    others = set().union(*(x for m, x in code.modes.items() if m not in PLAY))
    return {k for pc, k in constants(code, KIND).items() if pc in others}


@dataclass
class Made:
    """The constants that code writes to a field, by who can run the write."""

    kinds: dict[int, set[int]]
    sections: dict[str, set[int]]
    common: set[int]


def made(code: Code, field: int) -> Made:
    of = constants(code, field)

    def by(insns: set[int]) -> set[int]:
        return {value for pc, value in of.items() if pc in insns}

    kinds = {k: by(x) for k, x in code.kinds.items()}
    if field == KIND:
        for k in FROM_TABLE.keys() & kinds.keys():
            kinds[k] |= FROM_TABLE[k]
    return Made(
        kinds,
        {k: by(x) for k, x in code.sections.items()},
        by(code.common) - (NOT_MADE if field == KIND else set()),
    )


def spread(kinds: Iterable[int], makes: Mapping[int, set[int]]) -> set[int]:
    """These kinds, and all that they can become or make, one after the other."""
    out = set(kinds)
    while new := set().union(*(makes.get(k, set()) for k in out)) - out:
        out |= new
    return out


def named(code: Code) -> dict[int, set[int]]:
    """Every constant address of data from PROGRAM on, but for the sound's: address,
    and where the code names it. A base to which the code then adds a word of its table
    (ADDA.W x.L,An; ADD.W x.L,Dn) counts as the sum."""
    rom, out = code.rom, defaultdict(set)

    def note(at: int, pc: int) -> None:
        if PROGRAM <= at < len(rom) and not SOUND[0] <= at < SOUND[1]:
            out[at].add(pc)

    for pc, x in code.insns.items():
        load = x.op & 0xF1FF
        if load in (LEA, MOVEA, MOVE_D) and x.addresses:
            base, r = x.addresses[0][1], x.op >> 9 & 7
            add = (0xD079 if load == MOVE_D else 0xD0F9) | r << 9
            at, total = pc, None
            for _ in range(6):
                after = code.insns.get(at := at + code.insns[at].length)
                if after is None or (
                    after.op & 0xF1FF == load and after.op >> 9 & 7 == r
                ):
                    break
                if after.op == add:
                    total = base + signed(word(rom, after.addresses[0][1]))
                    break
            if total is not None:
                note(total, pc)
                continue
        if x.op >> 8 in (2, 4, 6, 0x0C) and x.op & 0xC0 == 0x80:
            continue  # ORI.L, SUBI.L, ADDI.L, CMPI.L: numbers
        for what, at in x.addresses:
            if what != "imm32" or not rom[pc + 2]:
                note(at, pc)
    return dict(out)


def queued(code: Code) -> dict[int, set[int]]:
    """The streams that code asks for by number: up to four in D0, one a byte, for a
    routine with a table of eight bytes each (at +4 the stream). A branch around the
    last load of D0 leaves the one before as well."""
    rom = code.rom
    # LEA table(PC),A0; MOVE.L -8(A0,D1.W),(A5)
    at = rom.index(bytes.fromhex("2AB010F8")) - 2
    table, out = at + signed(word(rom, at)), defaultdict(set)
    order = sorted(code.insns)
    for i, pc in enumerate(order):
        call = code.insns[pc]
        if call.kind != KIND_CALL or not at - 40 < (call.target or 0) < at:
            continue
        found: list[int] = []
        near = order[max(0, i - 6) : i]
        for last, before in zip([pc, *near], near, strict=False):
            op = code.insns[before].op
            if op != MOVE_D and op >> 8 != 0x70:  # MOVE.L #,D0; MOVEQ #,D0
                continue
            skip = code.insns[last]
            if skip.kind != KIND_BRANCH or not before < (skip.target or 0) <= pc:
                found = []  # no way around this one, so it is not one of two
            found.append(long(rom, before + 2) if op == MOVE_D else op & 0xFF)
        if not found:
            raise SystemExit(f"{pc:06X}: which streams it asks for was not found")
        for n in (n for numbers in found for n in numbers.to_bytes(4, "big")):
            if n:
                out[long(rom, table + 8 * n - 4)].add(pc)
    return dict(out)


def users(
    code: Code, kinds: Mapping[str, set[int]], where: Iterable[int]
) -> tuple[set[str], set[int]]:
    """The sections (of `kinds`: section, all that can be there) and the other modes
    that can run one of these instructions."""
    pcs = set(where)
    every = bool(pcs & code.common)
    running = {k for k, x in code.kinds.items() if pcs & x}
    return (
        {s for s, k in kinds.items() if every or pcs & code.sections[s] or running & k},
        {m for m, x in code.modes.items() if m not in PLAY and pcs & x},
    )
