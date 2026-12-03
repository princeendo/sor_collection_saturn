"""Rank a cartridge's routines by executed 68000 instructions (EXP-0042).

Input is a cartridge and a counts file with one line per executed
instruction address: ``PC COUNT [FIRST_FRAME]``, PC in hex. Such a file
comes from a ``-DMDRT_TRACE_HOOK`` build of ``tools/host_ref/mdrt/run_mdrt.c`` with
its instruction trace piped through a counter, so making one needs the
cartridge; this module only reads it.

A routine starts at the target of an executed ``BSR`` or ``JSR`` with a
static target. Each executed address belongs to the nearest routine entry
at or below it; addresses below the first entry belong to entry 0. Calls
through a register are not seen, so a routine reached only that way is
counted with the routine before it.

Usage: python -m tools.host_ref.m68k.hot_routines ROM COUNTS [--skip PC ...] [--top N]
"""

from __future__ import annotations

import argparse
import bisect
from collections.abc import Iterable, Mapping, Sequence
from dataclasses import dataclass
from pathlib import Path

from tools.host_ref.m68k.aot_recomp import RomReader, decode_insn


@dataclass
class Routine:
    """Executed instructions grouped under one call entry."""

    entry: int
    executed: int = 0
    distinct: int = 0
    calls: int = 0
    first: int = 0
    last: int = 0


def read_counts(path: Path) -> dict[int, int]:
    """Read ``PC COUNT [FIRST_FRAME]`` lines into {address: executions}."""
    counts: dict[int, int] = {}
    with path.open(encoding="ascii") as handle:
        for number, line in enumerate(handle, start=1):
            fields = line.split()
            if not fields:
                continue
            if len(fields) < 2:
                raise ValueError(f"{path}:{number}: expected PC COUNT")
            counts[int(fields[0], 16)] = int(fields[1])
    return counts


def call_entries(rom: RomReader, executed: Iterable[int]) -> set[int]:
    """Static targets of the executed BSR and JSR instructions."""
    entries: set[int] = set()
    for pc in executed:
        insn = decode_insn(rom, pc)
        if insn is None:
            continue
        is_bsr = (insn.op & 0xFF00) == 0x6100
        is_jsr = (insn.op & 0xFFC0) == 0x4E80
        if is_bsr or is_jsr:
            entries.update(t for t in insn.static_targets if t != pc + insn.length)
    return entries


def rank_routines(
    rom: RomReader, counts: Mapping[int, int], skip: Iterable[int] = ()
) -> list[Routine]:
    """Group executed addresses by routine, most executed first.

    Addresses in ``skip`` (a wait loop, say) are left out of every figure.
    """
    skipped = set(skip)
    entries = sorted(call_entries(rom, counts))
    routines: dict[int, Routine] = {}
    for pc in sorted(counts):
        if pc in skipped:
            continue
        index = bisect.bisect_right(entries, pc) - 1
        entry = entries[index] if index >= 0 else 0
        routine = routines.get(entry)
        if routine is None:
            calls = counts.get(entry, 0) if index >= 0 else 0
            routine = Routine(entry=entry, calls=calls, first=pc, last=pc)
            routines[entry] = routine
        routine.executed += counts[pc]
        routine.distinct += 1
        routine.last = max(routine.last, pc)
    return sorted(routines.values(), key=lambda r: (-r.executed, r.entry))


def format_table(routines: Sequence[Routine], top: int) -> list[str]:
    """One line per routine: share, running share, size, calls and span."""
    total = sum(r.executed for r in routines)
    lines = [f"executed {total} instructions in {len(routines)} routines"]
    running = 0
    for routine in routines[:top]:
        running += routine.executed
        lines.append(
            f"{routine.entry:06X} share {100 * routine.executed / total:5.1f}% "
            f"cum {100 * running / total:5.1f}% insns {routine.distinct:4d} "
            f"calls {routine.calls:8d} span {routine.first:06X}-{routine.last:06X}"
        )
    return lines


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Rank routines by executed 68000 instructions."
    )
    parser.add_argument("rom", type=Path, help="cartridge image")
    parser.add_argument("counts", type=Path, help="PC COUNT [FIRST_FRAME] lines")
    parser.add_argument(
        "--skip",
        action="append",
        default=[],
        metavar="PC",
        help="hex address to leave out (repeat for each wait-loop instruction)",
    )
    parser.add_argument("--top", type=int, default=30, help="routines to print")
    args = parser.parse_args(argv)
    rom = RomReader(args.rom.read_bytes())
    counts = read_counts(args.counts)
    routines = rank_routines(rom, counts, (int(pc, 16) for pc in args.skip))
    if not routines:
        parser.error("no executed instructions after --skip")
    print("\n".join(format_table(routines, args.top)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
