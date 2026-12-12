"""Derive AOT entry points from mdrt instruction traces (EXP-0022).

Reads ``PC MCLK`` traces written by an ``-DMDRT_TRACE_HOOK`` build of
``run_mdrt`` (``F n`` frame lines are skipped) and reports each address the
68000 reached other than by falling through from the previous instruction,
weighted by how many instructions ran in the straight-line run it started.
These are the block entries the translator needs: targets of indirect
jumps and returns, and the successors of instructions it cannot translate.
Output lines are ``PC COUNT`` in hex/decimal, hottest first.

A trace named ``-`` is read from standard input, and every trace is read
line by line, so a whole route's trace can be piped in instead of stored
(EXP-0047). ``--skip`` replaces the default skipped addresses (the first
game's VBlank polls) with the given ones.
"""

from __future__ import annotations

import argparse
import sys
from collections import Counter
from collections.abc import Iterable
from pathlib import Path

from tools.host_ref.m68k.aot_recomp import RomReader, decode_insn

# Two-instruction VBlank polls are fast-forwarded by the interpreter.
DEFAULT_SKIP = (0x01050C, 0x010510, 0x01051E, 0x010522)


def entries_from_trace(
    rom: RomReader, lines: Iterable[str], skip: set[int]
) -> Counter[int]:
    counts: Counter[int] = Counter()
    step_info: dict[int, tuple[int, bool] | None] = {}
    prev: int | None = None
    entry: int | None = None
    for line in lines:
        if not line or line[0] == "F" or line[0] == "\n":
            continue
        pc = int(line.split(" ", 1)[0], 16)
        if prev is not None:
            if prev not in step_info:
                insn = decode_insn(rom, prev)
                step_info[prev] = (
                    None if insn is None else (insn.length, insn.fallthrough)
                )
            info = step_info[prev]
            sequential = info is not None and info[1] and pc == prev + info[0]
            if not sequential:
                entry = pc
        else:
            entry = pc
        if entry is not None and pc not in skip:
            counts[entry] += 1
        prev = pc
    for pc in skip:
        counts.pop(pc, None)
    return counts


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("traces", type=Path, nargs="+")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument(
        "--skip",
        type=lambda v: int(v, 16),
        action="append",
        help="address (hex) to leave out, e.g. an idle poll; replaces the defaults",
    )
    args = parser.parse_args(argv)
    rom = RomReader(args.rom.read_bytes())
    skip = set(DEFAULT_SKIP if args.skip is None else args.skip)
    total: Counter[int] = Counter()
    for trace in args.traces:
        if str(trace) == "-":
            total.update(entries_from_trace(rom, sys.stdin, skip))
        else:
            with trace.open(encoding="utf-8") as lines:
                total.update(entries_from_trace(rom, lines, skip))
    with args.output.open("w", encoding="utf-8") as out:
        out.write("# AOT entry points: PC COUNT (instructions run from that entry)\n")
        for pc, count in sorted(total.items(), key=lambda kv: (-kv[1], kv[0])):
            if pc < rom.size:
                out.write(f"{pc:06X} {count}\n")
    print(f"{len(total)} entry points written to {args.output}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
