"""The tables of *SoR3*'s program, compared between the USA and Japan (M4.2c).

``editions.py`` compares a table only up to the next address that an instruction names,
though the code may read on past it. So the tables that lead to code are compared here
once more, entry by entry, as far as the program's data has entries of the manifest's
tables; and the routines whose other tables were cut before a difference are named.
"""

from __future__ import annotations

from bisect import bisect_right
from collections.abc import Collection, Mapping, Sequence
from dataclasses import dataclass
from typing import Any

from tools.decomp.editions import DATA_CLASSES, Alignment

DATA_END = 0x04D400  # of the program and its tables
FURTHER = 0x1000  # bytes after a cut in which a difference counts
LONG = ("ptr32", "data-ptr32", "record-ptr32")
SELF = ("tracked", "nested16", "passed")


def number(rom: bytes, at: int, size: int) -> int:
    return int.from_bytes(rom[at : at + size], "big", signed=size == 2)


@dataclass(frozen=True)
class Slot:
    """An entry of a table: a longword, or a word, the distance from ``base``."""

    size: int
    base: int
    to: int


def slots(
    rom: bytes,
    covered: Sequence[int],
    tables: Collection[Mapping[str, Any]],
    lift: Collection[int],
    end: int = DATA_END,
) -> dict[int, Slot]:
    """The entries of tables that lead to code, by their address: in data, a longword
    that is an entry to lift of such a table; a word with a neighbour, both distances
    from themselves to entries of one table; and the words of a table behind a jump."""

    def entries(t: Mapping[str, Any]) -> set[int]:
        return {int(e, 16) for e in t["entries"]}

    longs = set[int]().union(*(entries(t) for t in tables if t["kind"] in LONG))
    near = [entries(t) for t in tables if t["kind"] in SELF]
    out: dict[int, Slot] = {}
    for at in range(0, end, 2):
        if covered[at]:
            continue
        if not covered[at + 3] and (v := number(rom, at, 4)) in longs & {*lift}:
            out[at] = Slot(4, 0, v)
            continue
        v = at + number(rom, at, 2)
        beside = {n + number(rom, n, 2) for n in (at - 2, at + 2) if not covered[n]}
        if any(v in found and beside & found for found in near):
            out[at] = Slot(2, at, v)
    for t in tables:
        base = int(t["base"], 16)
        if t["kind"] == "pc16" and base < end:
            for at in range(base, base + 0x200, 2):
                if covered[at]:
                    break
                if (v := base + number(rom, at, 2)) in entries(t):
                    out[at] = Slot(2, base, v)
    return out


def differences(
    both: Alignment, here: Mapping[int, Slot], there: Mapping[int, Slot]
) -> tuple[list[tuple[int, int, int, int | None]], list[tuple[int, int]]]:
    """(entry of a table, where it leads, its place in b, where that leads) for each of
    a's ``here`` that does not lead to the partner. Two places in one pair of routines
    that have no partner of their own agree. And (entry, where it leads) for each of
    b's ``there`` that is the place of none of a's."""
    a, b, back = both.a, both.b, set(both.code.values())
    named = sorted(x for x in both.refs if x < DATA_END)

    def agree(v: int, w: int) -> bool:
        x, y = a.owner.get(v), b.owner.get(w)
        apart = v not in both.code and w not in back and y is not None
        return both.code.get(v) == w or (apart and both.pairs.get(x or 0) == y)

    out, met = [], set[int]()
    for at, slot in sorted(here.items()):
        # Its own partner, or as far behind that of the address named before it.
        places = [both.place[at]] if both.place[at] >= 0 else []
        if i := bisect_right(named, at):
            places.append(both.refs[named[i - 1]] + at - named[i - 1])
        met.update(places)
        found = []
        for y in places:
            base = y - (at - slot.base) if slot.base else 0
            found.append((y, base + number(b.rom, y, slot.size)))
        # An equal longword in programs laid out differently is a number.
        if not any(
            agree(slot.to, w) or (slot.size == 4 and slot.to == w) for _, w in found
        ):
            y, w = found[0] if found else (0, -1)
            out.append((at, slot.to, y, w if w in b.owner else None))
    return out, [(y, s.to) for y, s in sorted(there.items()) if y not in met]


def compare(
    both: Alignment,
    tables: Sequence[Collection[Mapping[str, Any]]],
    lift: Sequence[Collection[int]],
) -> tuple[list[tuple[int, int, int, int | None]], list[tuple[int, int]]]:
    """``differences`` for the tables of both manifests. A table behind a jump of a
    routine without a partner is that routine's own."""
    found = []
    paired = both.pairs.keys(), set(both.pairs.values())
    for p, have, all_, e in zip((both.a, both.b), paired, tables, lift, strict=True):
        left = [
            t
            for t in all_
            if t["kind"] != "pc16"
            or any(p.owner.get(int(s, 16)) in have for s in t["sites"])
        ]
        found.append(slots(p.rom, p.graph.covered, left, e))
    return differences(both, *found)


def cut(both: Alignment, starts: Collection[int]) -> tuple[set[int], int]:
    """Of the routines of a that have a partner, those with a table whose comparison
    ended at another name, with a difference in the data that goes on from there; and
    how many have a table that ended so at all."""
    a, (kinds, _) = both.a, both.kinds
    other = {DATA_CLASSES.index(k) + 1 for k in ("changed", "only")}
    found, ended = set[int](), set[int]()
    for x in starts:
        for pc, _ in both.matches(x, both.pairs[x]):
            for kind, t in a.tokens[pc].refs:
                if kind not in ("data", "imm32") or not 0x200 <= t < len(a.rom):
                    continue
                if kind == "imm32" and a.tokens[pc].shape[0] & 0xF1FF != 0x207C:
                    continue
                table = a.table(pc, t)
                if not table or a.graph.names_data(pc, t) == "end":
                    continue
                if table.stop >= len(a.rom) or a.graph.covered[table.stop]:
                    continue
                ended.add(x)
                for at in range(table.stop, min(table.stop + FURTHER, len(a.rom))):
                    if a.graph.covered[at]:
                        break
                    if kinds[at] in other:
                        found.add(x)
                        break
    return found, len(ended)
