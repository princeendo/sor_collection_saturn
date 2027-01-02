"""Print what an author needs to lift rows of SoR3's queue: the code, in all editions.

    ./invenv.sh python -m tools.decomp.sor3_brief --batch 11 --file sor3_foe_b011_cold.c

For each row its line of the queue, its instructions (``listing.py``'s, shortened), its
computed jumps' targets, and below an instruction the other editions' form where a
number in it differs (column ``values``); last, the code that only another
edition has (``jp_new``). The output is cartridge code: never put it in git.
"""

from __future__ import annotations

import argparse
import re
import sys
from collections.abc import Iterator, Mapping, Sequence
from typing import Any

from tools.decomp.sor3_m42 import INPUTS, ROMS
from tools.decomp.sor3_parity import HOME
from tools.decomp.sor3_rows import queue_rows, read_rows
from tools.host_ref.m68k.listing import listing

SHORTER = [
    (r"uint32_t (?=i_)|i_[0-9a-f]{6}_|\baot_|\bAOT_|cpu->|cpu, |cyc \+= [^;]*; ?", ""),
    (r"\(int32_t\)(?=\(int)|\(uint(?:8|16|32)_t\)|\buint(?:8|16)_t ", ""),
    (r"0x0*([0-9A-F]+)u?\b", r"$\1"),
    (r"exit_pc = ", "-> "),
    (r"; *$", ""),
    (r"^$", "nop"),
]


# What the listing prints as ``??``; the carry is bit 0 of SR and often a routine's result.
UNDECODED = {
    0x007C: "ori #$%04X,SR (bit 0: the carry)",
    0x027C: "andi #$%04X,SR (bit 0: the carry)",
    0x46FC: "move #$%04X,SR",
    0x4E73: "rte",
}


def shown(rom: bytes, pc: int) -> str:
    line = next(listing(rom, pc, pc))
    if "??" not in line:
        return short(line)
    op, word = (int.from_bytes(rom[at : at + 2]) for at in (pc, pc + 2))
    what = UNDECODED.get(op, "not decoded: read the cartridge's bytes")
    what = what.replace("%04X", f"{word:04X}")
    return f"{pc:06X} {op:04X} {word:04X}                {what}"


def short(line: str) -> str:
    pc, rest = line.split(" ", 1)
    words, _, body = rest.partition("  ")
    body = re.sub(r"^\s*(?:var|\d+) +", "", body)
    for old, new in SHORTER:
        body = re.sub(old, new, body)
    return f"{pc} {words:<24} {body}"


def brief(row: Mapping[str, Any], roms: Mapping[str, bytes]) -> Iterator[str]:
    first = next(iter(row["at"]))

    def mark(ed: str, pc: int) -> str:
        """How the instruction is not the same in all editions."""
        said = row["marks"][ed].get(f"{pc}")
        return f"   <- {said}" if said else ""

    lines: dict[str, dict[str, list[tuple[int, str]]]] = {}
    for ed, cells in row["insns"].items():
        for pc, name in cells.items():
            lines.setdefault(name.split(" ")[0], {}).setdefault(ed, []).append(
                (int(pc), name)
            )
    for ed, cells in row["insns"].items():
        for pc, name in sorted((int(p), n) for p, n in cells.items()):
            called = name.split(" ")[0]
            if ed != first and first in lines[called]:
                continue  # shown below the first edition's
            yield f"{ed} " + shown(roms[ed], pc) + mark(ed, pc)
            for other, theirs in lines[called].items():
                for at, variant in theirs:
                    if other != ed and variant != name:
                        line = shown(roms[other], at)
                        yield f"   {other} {line}{mark(other, at)}"
        targets = [f"{s:06X}>{t:06X}" for s, t, *_ in row["jumps"][ed]]
        if targets:
            yield f"{ed} jumps: " + " ".join(targets)


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    ap.add_argument("--batch", type=int)
    ap.add_argument("--file")
    ap.add_argument("--rows", nargs="+", default=[])
    args = ap.parse_args(argv)
    facts = read_rows(HOME / "rows.json")
    roms = {ed: (INPUTS / name).read_bytes() for ed, name in ROMS.items()}
    for name, line in queue_rows().items():
        wanted = str(args.batch) == line["batch"] and args.file in (None, line["file"])
        if name not in args.rows and not wanted:
            continue
        places = ", ".join(f"{ed} ${at:06X}" for ed, at in facts[name]["at"].items())
        print(f"\n== {name} ({places})")
        print(
            "   "
            + "; ".join(f"{k}={v}" for k, v in line.items() if v not in ("-", "0"))
        )
        print("\n".join(brief(facts[name], roms)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
