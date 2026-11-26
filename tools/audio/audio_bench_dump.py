"""Read the Saturn audio cost benchmark dump (EXP-0028) from a Mednafen .bkr.

The benchmark writes "SAB1", the frame count, the field count (4) and the
32-bit sample digest, then per frame the FM, PSG, mix and sound RAM write
times in FRT/128 ticks, all big-endian. One refresh is 3,507 ticks.
"""

from __future__ import annotations

import argparse
import sys
from collections.abc import Sequence
from pathlib import Path

FIELDS = ("fm", "psg", "mix", "out")
REFRESH_TICKS = 3507


def parse(data: bytes) -> tuple[int, list[tuple[int, ...]]]:
    if data[:4] != b"SAB1":
        raise ValueError("no SAB1 audio benchmark dump in this backup RAM image")
    frames = int.from_bytes(data[4:6], "big")
    width = int.from_bytes(data[6:8], "big")
    if width != len(FIELDS):
        raise ValueError(f"unsupported field count {width}")
    digest = int.from_bytes(data[8:12], "big")
    rows = []
    for f in range(frames):
        base = 12 + 2 * width * f
        rows.append(
            tuple(
                int.from_bytes(data[base + 2 * k : base + 2 * k + 2], "big")
                for k in range(width)
            )
        )
    return digest, rows


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("bkr", type=Path)
    args = parser.parse_args(argv)
    try:
        digest, rows = parse(args.bkr.read_bytes())
    except (OSError, ValueError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1
    print(f"frames {len(rows)}, sample digest {digest:08X}")
    print("field     mean     p50     p90     max   refreshes(mean)")
    totals = [sum(row) for row in rows]
    for name, values in (
        *((n, [r[k] for r in rows]) for k, n in enumerate(FIELDS)),
        ("total", totals),
    ):
        ordered = sorted(values)
        mean = sum(values) / len(values)
        print(
            f"{name:6s} {mean:8.0f} {ordered[len(ordered) // 2]:7d} "
            f"{ordered[int(len(ordered) * 0.9)]:7d} {ordered[-1]:7d} "
            f"{mean / REFRESH_TICKS:10.2f}"
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
