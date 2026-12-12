"""Name the sampling profiler's histogram from a Mednafen save state (EXP-0067).

A BENCH_SAMPLE=1 image counts timer samples in 64-byte buckets of High WRAM
(saturn/port/sampler.h), as saturating 16-bit words at Low WRAM 0x00220000,
then one "other" bucket (outside High WRAM: cold translated code in Low WRAM,
the BIOS) and one "wait" bucket (the benchmark waiting for the display). Run
the image with MEDNAFEN_ARGS containing `-autosave 1`; the save state holds
Low WRAM. The build folder keeps `sampler.nm` (`sh2eb-elf-nm -n` of the ELF).

    python -m tools.saturn.sample_profile STATE BUILD/sampler.nm [--top 40]

Each bucket is credited to the text symbol its start address falls in. The
output lists the functions by samples, then the class totals of
tools/saturn/sample_map.py.

`--spike` reads a BENCH_SAMPLE_SPIKE=N image (EXP-0071): only the samples of
frames slower than N ticks, plus the cold translated code's Low WRAM
histogram (1 KiB buckets from 0x00229000), credited to its region symbols.
"""

from __future__ import annotations

import argparse
import bisect
import struct
import sys
from collections import Counter
from collections.abc import Sequence
from pathlib import Path

from tools.saturn.frame_records import read_state
from tools.saturn.sample_map import ADDRESS_MASK, CLASS_NAMES, classify, parse_nm

BASE = 0x06004000
SPAN = 0x000FC000
SHIFT = 6
BUCKETS = SPAN >> SHIFT
HIST_OFFSET = 0x00220000 - 0x00200000  # in Low WRAM
SATURATED = 0xFFFF
LOW_BASE = 0x00229000
LOW_SHIFT = 10
LOW_BUCKETS = (0x00300000 - LOW_BASE) >> LOW_SHIFT
LOW_HIST_OFFSET = 0x00228800 - 0x00200000


def histogram(low_wram: bytes) -> tuple[list[int], int, int]:
    """(High WRAM buckets, other, wait); Mednafen keeps work RAM as
    little-endian words."""
    words = struct.unpack_from(f"<{BUCKETS + 2}H", low_wram, HIST_OFFSET)
    return list(words[:BUCKETS]), words[BUCKETS], words[BUCKETS + 1]


def spike_histogram(low_wram: bytes) -> tuple[list[int], int, int, int]:
    """(cold code buckets, frames kept, samples kept, frames that filled the buffer).

    The 32-bit totals are big-endian on the SH-2, so each is two of
    Mednafen's little-endian words, high word first."""
    words = struct.unpack_from(f"<{LOW_BUCKETS + 6}H", low_wram, LOW_HIST_OFFSET)
    t = words[LOW_BUCKETS:]
    return (
        list(words[:LOW_BUCKETS]),
        (t[0] << 16) | t[1],
        (t[2] << 16) | t[3],
        (t[4] << 16) | t[5],
    )


def by_function(
    buckets: Sequence[int],
    symbols: Sequence[tuple[int, str]],
    base: int = BASE,
    shift: int = SHIFT,
) -> Counter[str]:
    starts = [addr & ADDRESS_MASK for addr, _ in symbols]
    names = [name for _, name in symbols]
    totals: Counter[str] = Counter()
    for index, count in enumerate(buckets):
        if not count:
            continue
        addr = base + (index << shift)
        at = bisect.bisect_right(starts, addr) - 1
        totals[names[at] if at >= 0 else "?"] += count
    return totals


def report(
    buckets: Sequence[int],
    other: int,
    wait: int,
    symbols: Sequence[tuple[int, str]],
    top: int,
) -> str:
    funcs = by_function(buckets, symbols)
    total = sum(buckets) + other + wait
    busy = total - wait
    saturated = sum(1 for c in buckets if c == SATURATED)
    out = [
        f"{total} samples: {busy} busy, {wait} waiting for the display, {other} outside"
        f" High WRAM; {saturated} saturated buckets"
    ]
    out.append("   samples  busy%  function")
    for name, count in funcs.most_common(top):
        out.append(f"{count:10} {100.0 * count / busy:6.2f}  {name}")
    classes: Counter[str] = Counter()
    for name, count in funcs.items():
        classes[CLASS_NAMES[classify(name)[0]]] += count
    classes["other (outside High WRAM)"] += other
    out.append("class totals:")
    for name, count in classes.most_common():
        out.append(f"{count:10} {100.0 * count / busy:6.2f}  {name}")
    return "\n".join(out) + "\n"


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    parser.add_argument("state", type=Path)
    parser.add_argument("nm", type=Path)
    parser.add_argument("--top", type=int, default=40)
    parser.add_argument(
        "--spike",
        action="store_true",
        help="a BENCH_SAMPLE_SPIKE image: also the cold code histogram",
    )
    args = parser.parse_args(argv)
    low = read_state(args.state)["MAIN"]["WorkRAML"]
    buckets, other, wait = histogram(low)
    symbols = parse_nm(args.nm.read_text(encoding="utf-8"))
    if args.spike:
        cold, frames, kept, full = spike_histogram(low)
        sys.stdout.write(
            f"{frames} slow frames, {kept} samples kept"
            f" ({kept / max(frames, 1):.1f} a frame), {full} filled the buffer;"
            f" the WAIT bucket counts every frame\n"
        )
    sys.stdout.write(report(buckets, other, wait, symbols, args.top))
    if args.spike:
        funcs = by_function(cold, symbols, LOW_BASE, LOW_SHIFT)
        total = sum(cold)
        sys.stdout.write(
            f"cold code, {total} of the {other} samples outside High WRAM:\n"
        )
        for name, count in funcs.most_common(args.top):
            sys.stdout.write(
                f"{count:10} {100.0 * count / max(total, 1):6.2f}  {name}\n"
            )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
