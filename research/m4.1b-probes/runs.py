"""Sections 1 and 4 of the record: what ran, and the data by region and by kind."""

from __future__ import annotations

import itertools
from collections import Counter

from common import aligned, program, two_runs
from tools.decomp.editions import DATA_CLASSES, Program, blank
from tools.decomp.m68k_decode import KIND_JUMP, KIND_RETURN

# The loop that sums the cartridge at power-on reads every byte.
CHECKSUM = 0x000374
SOUND = range(0x1A8000, 0x1D0000)
REGIONS = (0x200, 0x4D400, 0x50000, 0x114BC0, 0x131800, 0x18E3BE, 0x1A8000, 0x1D0000)
REGIONS += (0x200000, 0x230000, 0x2F8D00, 0x300000)
# The USA routines that read each kind (what each does was read in its code).
KINDS = {
    "art, plain (DMA)": (),
    "art, packed": (0x00149C, 0x0014DE, 0x001540),
    "maps, packed": (0x001592, 0x001650, 0x001700),
    "map lists": (0x031B60,),
    "sprite frames": (0x001A98, 0x001B48, 0x001BBE, 0x001C44),
    "animation scripts": (0x010006,),
    "hit boxes": (0x024272, 0x0242E6),
    "palettes, packed": (0x001180,),
    "ASCII text and font": (0x04A000, 0x04A126),
    "recorded pads": (0x000F06,),
    "Z80 program": (0x1A8A42,),
}


def unclaimed(p: Program) -> tuple[int, int]:
    """Runs of data in the program area that decode as five or more instructions up
    to a return or jump: at most this much is code that nothing found refers to."""
    g, runs, size, pc = p.graph, 0, 0, 0x200
    while pc < 0x4D400:
        at, n = pc, 0
        while not g.covered[at] and (insn := g.decode(at)) is not None:
            at, n = at + insn.length, n + 1
            if insn.kind in (KIND_RETURN, KIND_JUMP):
                break
        else:
            n = 0
        if n >= 5:
            runs, size = runs + 1, size + at - pc
        pc = at if n >= 5 else pc + 2
    return runs, size


def is_only(kind: int) -> bool:
    return kind == 1 + DATA_CLASSES.index("only")


def main() -> None:
    for name in ("usa", "jp", "eu"):
        g = program(name).graph
        runs = two_runs(name)
        ran = set().union(*(u.ran for u in runs))
        read = {
            pc: u.reader[pc]
            for u in runs
            for pc in range(0x200, 0x4D400)
            if g.covered[pc] and u.reader[pc] not in (0, CHECKSUM)
        }
        print(
            f"{name}: {len(g.routines)} entries, {len(g.code)} instructions,"
            f" {sum(g.code.values())} B of code,"
            f" {sum(n for pc, n in g.code.items() if pc in SOUND)} B of them sound;"
            f" ran {[len(u.ran) for u in runs]}, both {len(ran)},"
            f" not listed {len(ran - set(g.code))};"
            f" entries that ran {len(ran & set(g.routines))};"
            f" code bytes read as data {len(read)}, by"
            f" {' '.join(f'{pc:06X}' for pc in sorted(set(read.values())))};"
            f" computed jumps without targets"
            f" {len({s for r in g.routines.values() for s in r.dynamic_sites})};"
            f" unclaimed (runs, B) {unclaimed(program(name))}"
        )
    al = aligned("usa", "jp")
    kinds, there = al.kinds
    pad = blank(al.a.rom)
    print("\nby region, USA - Japan:", *DATA_CLASSES, end=" ")
    print("= all; in runs of 32 or more equal bytes: only, all")
    for lo, hi in itertools.pairwise(REGIONS):
        c = Counter(kinds[lo:hi])
        print(
            f"  {lo:06X}-{hi - 1:06X}",
            *(c[i + 1] for i in range(5)),
            "=",
            hi - lo - c[0],
            *(
                sum(pad[x] and k(kinds[x]) for x in range(lo, hi))
                for k in (is_only, bool)
            ),
        )
    print("the longest such runs of data, with their class and byte:")
    for p, ks in ((al.a, kinds), (al.b, there)):
        mask, start, found = blank(p.rom), 0, Counter[tuple[int, str, int]]()
        for x, k in enumerate(ks):
            if mask[x] and k:
                if not mask[x - 1] or (ks[x - 1], p.rom[x - 1]) != (k, p.rom[x]):
                    start = x
                found[start, DATA_CLASSES[k - 1], p.rom[x]] += 1
        ff = Counter[tuple[str, bool]]()
        for (_, k, v), n in found.items():
            ff[k, v == 0xFF] += n
        print(f"  {p.name}, class and whether FF:", dict(ff))
        for (x, k, v), n in found.most_common(16):
            print(f"  {p.name} {x:06X} {n} {k} {v:02X}")
    owner = al.a.owner
    by: dict[str, Counter[int]] = {k: Counter() for k in KINDS}
    of = {r: k for k, rs in KINDS.items() for r in rs}
    rest: Counter[str] = Counter()
    runs = two_runs("usa")
    for x in range(0x200, len(al.a.rom)):
        if not kinds[x]:
            continue
        readers = [
            owner.get(pc) for u in runs if (pc := u.reader[x]) not in (0, CHECKSUM)
        ]
        if any(u.dma[x] for u in runs):
            by["art, plain (DMA)"][kinds[x]] += 1
        elif readers and readers[0] is not None:
            if readers[0] in of:
                by[of[readers[0]]][kinds[x]] += 1
            else:
                rest[f"{readers[0]:06X}"] += 1
    print("\nby kind, bytes that the two USA runs read:", *DATA_CLASSES)
    for kind, c in by.items():
        print(f"  {kind:22}", sum(c.values()), "=", *(c[i + 1] for i in range(5)))
    read_blank = sum(
        pad[x]
        and is_only(kinds[x])
        and any(u.reader[x] not in (0, CHECKSUM) for u in runs)
        for x in range(len(pad))
    )
    print("  only, in runs of 32 or more equal bytes, and read:", read_blank)
    print("  other readers:", sum(rest.values()), rest.most_common(6))


main()
