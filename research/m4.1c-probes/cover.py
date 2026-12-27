"""What the routes of M4.1c run, against the routines and instructions of M4.1b's list.

cover.py [left]: reads the $OUT/NAME.cover files that replay.py made. For each edition:
what each route runs and what it alone runs, the totals, and how the code that ran in
the stages splits by stage. "left" also prints the routines of which no instruction ran,
with their size.
"""

from __future__ import annotations

import os
import sys
from collections import Counter
from collections.abc import Iterable, Mapping
from itertools import groupby
from pathlib import Path

from tools.decomp.editions import Program

ROOT = Path(__file__).resolve().parents[2]
ROMS = {
    "us": "streets-of-rage-3-usa.md",
    "jp": "bare-knuckle-3-japan.md",
    "eu": "streets-of-rage-3-europe.md",
}
SOUND = range(0x1A8000, 0x1D0000)


STAGES = 0xFF  # bits of a .cover file: stage 0 to 7; above them battle, demos, screens


def ran(path: Path) -> dict[int, int]:
    """The instructions of a .cover file, each with its bits."""
    pairs = (line.split() for line in path.read_text().splitlines())
    return {int(pc, 16): int(bits, 16) for pc, bits in pairs}


def together(runs: Iterable[Mapping[int, int]]) -> dict[int, int]:
    total: dict[int, int] = {}
    for run in runs:
        for pc, bits in run.items():
            total[pc] = total.get(pc, 0) | bits
    return total


def split(bits: Mapping[int, int], size: Mapping[int, int]) -> dict[str, list[int]]:
    """The bytes that ran in a stage, by the stages they ran in: those that ran nowhere
    else, and those that also ran in battle, a demo or a screen."""
    rows = {f"stage {n} only": [0, 0] for n in range(8)}
    rows |= {"several stages": [0, 0], "all eight stages": [0, 0]}
    for at, b in bits.items():
        stages = b & STAGES
        if not stages or at not in size:
            continue
        name = "all eight stages" if stages == STAGES else "several stages"
        if stages.bit_count() == 1:
            name = f"stage {stages.bit_length() - 1} only"
        rows[name][b > STAGES] += size[at]
    return rows


def count(program: Program, pcs: Iterable[int]) -> str:
    """Entries that ran, routines with an instruction that ran, instructions, bytes."""
    code, routines = program.graph.code, program.graph.routines
    here = set(pcs) & set(code)
    some = {program.owner[pc] for pc in here if pc in program.owner}
    parts = len(here & set(routines)), len(some), len(here), sum(code[p] for p in here)
    return " ".join(f"{n:7,}" for n in parts)


def main() -> None:
    for tag, rom in ROMS.items():
        program = Program(tag, (ROOT / "local/inputs" / rom).read_bytes(), "sor3")
        code = program.graph.code
        files = sorted(Path(os.environ["OUT"]).glob(f"{tag}-*.cover"))
        runs = {p.stem: ran(p) for p in files}
        print(f"\n{tag}: entries, routines, instructions, bytes")
        print(f"  {'in all':18}", count(program, code))
        for name, pcs in runs.items():
            others = set[int]().union(*(r for n, r in runs.items() if n != name))
            alone = len((set(pcs) - others) & set(code))
            print(f"  {name:18}", count(program, pcs), f"  alone {alone:,}")
        bits = together(runs.values())
        total = set(bits)
        print(f"  {'together':18}", count(program, total))
        print("  of it the sound driver", count(program, total & set(SOUND)))
        print("  not in the list:", len({p for p in total if p >= 0x200} - set(code)))
        size = Counter[int]()  # of each routine, with what did not run of it
        by_routine: dict[int, int] = {}
        for p, n in code.items():
            start = program.owner.get(p, p)
            size[start] += n
            by_routine[start] = by_routine.get(start, 0) | bits.get(p, 0)
        halves = split(bits, code), split(by_routine, size)
        print("  bytes that ran in a stage | whole routines of which something did,")
        print("  each: nowhere else, also in battle, a demo or a screen")
        for row in halves[0]:
            print(f"  {row:18}", *(f"{n:8,}" for half in halves for n in half[row]))
        if "left" not in sys.argv:
            continue
        whole = {s: n for s, n in size.items() if not by_routine[s]}
        print(f"  nothing ran of routines: {len(whole)}, {sum(whole.values())} B:")
        for block, group in groupby(sorted(whole), key=lambda s: s >> 12):
            items = " ".join(f"{s:06X}:{whole[s]}" for s in group)
            print(f"    ${block:03X}xxx {items}")


if __name__ == "__main__":
    main()
