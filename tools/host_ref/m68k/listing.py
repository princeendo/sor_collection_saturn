"""Print a 68000 code listing from a cartridge image (EXP-0043).

There is no 68000 disassembler in the project. This prints, for each
instruction in an address range, its opcode words, the translator's cycle
count and the translator's C for it (``tools.host_ref.m68k.aot_recomp``), which is
how the native rewrite reads the original code. Words the translator cannot
decode are printed as ``??`` one word at a time.

With ``--counts FILE`` (lines of ``PC COUNT [FIRST_FRAME]``, hex PC, as the
sizing traces of EXP-0042 write them) each line also shows how often the
instruction executed.

The listing is derived from the cartridge: keep its output out of tracked
files.

Usage: python -m tools.host_ref.m68k.listing ROM FIRST LAST [--counts FILE]
"""

from __future__ import annotations

import argparse
from collections.abc import Iterator, Sequence
from pathlib import Path

from tools.host_ref.m68k.aot_recomp import RomReader, decode_insn


def read_counts(path: Path) -> dict[int, int]:
    """Read ``PC COUNT ...`` lines (hex PC, decimal count) into a dict."""
    counts: dict[int, int] = {}
    for number, line in enumerate(path.read_text().splitlines(), start=1):
        fields = line.split()
        if not fields:
            continue
        if len(fields) < 2:
            raise ValueError(f"{path}:{number}: expected PC COUNT, got {line!r}")
        counts[int(fields[0], 16)] = int(fields[1])
    return counts


def listing(
    data: bytes, first: int, last: int, counts: dict[int, int] | None = None
) -> Iterator[str]:
    """Yield one line per instruction starting in [first, last]."""
    if first < 0 or last < first:
        raise ValueError(f"bad range {first:#x}-{last:#x}")
    rom = RomReader(data)
    pc = first & ~1
    while pc <= last and pc + 2 <= len(data):
        insn = decode_insn(rom, pc)
        count = "" if counts is None else f"[{counts.get(pc, 0):9d}] "
        if insn is None:
            yield f"{pc:06X} {count}?? {data[pc]:02X}{data[pc + 1]:02X}"
            pc += 2
            continue
        words = " ".join(
            f"{data[a]:02X}{data[a + 1]:02X}"
            for a in range(pc, min(pc + insn.length, len(data) - 1), 2)
        )
        cycles = str(insn.fixed_cycles) if insn.fixed_cycles is not None else "var"
        body = " ".join(line.strip() for line in insn.lines)
        yield f"{pc:06X} {count}{words:<24} {cycles:>4}  {body}"
        pc += insn.length


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("rom", type=Path)
    parser.add_argument("first", type=lambda s: int(s, 16), help="hex address")
    parser.add_argument("last", type=lambda s: int(s, 16), help="hex address")
    parser.add_argument("--counts", type=Path, help="PC COUNT file")
    args = parser.parse_args(argv)
    counts = read_counts(args.counts) if args.counts is not None else None
    for line in listing(args.rom.read_bytes(), args.first, args.last, counts):
        print(line)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
