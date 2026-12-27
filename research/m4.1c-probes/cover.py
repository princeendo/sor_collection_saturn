"""What the routes of M4.1c run, against the routines and instructions of M4.1b's list.

cover.py [left]: reads the $OUT/NAME.cover files that replay.py made. For each edition:
what each route runs and what it alone runs, and the totals. "left" also prints the
routines of which no instruction ran, by size.
"""

from __future__ import annotations

import os
import sys
from collections.abc import Iterable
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


def ran(path: Path) -> set[int]:
    """The instructions of a --pc-cover file."""
    return {int(line.split()[0], 16) for line in path.read_text().splitlines()}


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
            alone = len((pcs - others) & set(code))
            print(f"  {name:18}", count(program, pcs), f"  alone {alone:,}")
        total = set[int]().union(*runs.values())
        print(f"  {'together':18}", count(program, total))
        print("  of it the sound driver", count(program, total & set(SOUND)))
        print("  not in the list:", len({p for p in total if p >= 0x200} - set(code)))
        if "left" not in sys.argv:
            continue
        rest = sorted(set(code) - total)
        size = {
            start: sum(code[p] for p in pcs)
            for start, pcs in (
                (s, list(group))
                for s, group in groupby(rest, key=lambda p: program.owner.get(p, 0))
            )
        }
        touched = {program.owner.get(p) for p in total}
        whole = {s: n for s, n in size.items() if s not in touched}
        print(f"  routines never entered: {len(whole)}, {sum(whole.values())} B:")
        for block, group in groupby(sorted(whole), key=lambda s: s >> 12):
            items = " ".join(f"{s:06X}:{whole[s]}" for s in group)
            print(f"    ${block:03X}xxx {items}")


if __name__ == "__main__":
    main()
