"""Compare mdrt's modelled DAC writes with the reference's, play by play (EXP-0021).

Usage: compare_dac_logs.py ZRAM_IMAGE REFERENCE_DAC_LOG MDRT_DAC_LOG MAILBOX_LOG

Both logs hold ``FRAME MCLK VALUE`` lines; mdrt adds the request byte on the
first write of each play. The reference log is split into plays by matching
each request's decoded sample in order (EXP-0020). Each mdrt play is paired
with the reference play of the same request that starts closest in time.
"""

from __future__ import annotations

import statistics
import sys
from pathlib import Path

from tools.z80.sor1_dac import DacState, decode

FRAME_MCLK = 262 * 3420


def reference_plays(
    zram: bytes, path: Path, requests: list[int]
) -> list[tuple[int, int, list[int]]]:
    rows = [line.split() for line in path.read_text().splitlines()]
    values = [int(v, 16) for *_, v in rows]
    times = [int(f) * FRAME_MCLK + int(c) for f, c, _ in rows]
    plays = []
    pos = 0
    for request in requests:
        seq = decode(zram, request - 0x81, DacState(0))
        n = 0
        while n < len(seq) and pos + n < len(values) and values[pos + n] == seq[n]:
            n += 1
        if n:
            plays.append((request, times[pos], values[pos : pos + n]))
        pos += n
    if pos != len(values):
        raise SystemExit(f"reference: unexplained writes from {pos}")
    return plays


def mdrt_plays(path: Path) -> list[tuple[int, int, list[int]]]:
    plays: list[tuple[int, int, list[int]]] = []
    for line in path.read_text().splitlines():
        parts = line.split()
        value = int(parts[2], 16)
        if len(parts) == 4:
            start = int(parts[0]) * FRAME_MCLK + int(parts[1])
            plays.append((int(parts[3], 16), start, []))
        plays[-1][2].append(value)
    return plays


def main() -> int:
    if len(sys.argv) != 5:
        print(__doc__)
        return 2
    zram = Path(sys.argv[1]).read_bytes()
    mailbox = [line.split() for line in Path(sys.argv[4]).read_text().splitlines()]
    requests = [
        int(p[3], 16) for p in mailbox if p[2] == "1FFF" and int(p[3], 16) != 0x85
    ]
    ref = reference_plays(zram, Path(sys.argv[2]), requests)
    ours = mdrt_plays(Path(sys.argv[3]))
    offsets = []
    lengths = []
    value_errors = 0
    for request, start, values in ours:
        expected = decode(zram, request - 0x81, DacState(0))
        if values != expected[: len(values)]:
            value_errors += 1
        match = min(
            (p for p in ref if p[0] == request),
            key=lambda p: abs(p[1] - start),
        )
        offsets.append(start - match[1])
        lengths.append(len(values) - len(match[2]))
    print(f"plays: reference {len(ref)}, mdrt {len(ours)}; value errors {value_errors}")
    print(
        f"writes: reference {sum(len(p[2]) for p in ref)}, "
        f"mdrt {sum(len(p[2]) for p in ours)}"
    )
    print(
        "start offset (mclk): median",
        statistics.median(offsets),
        "range",
        min(offsets),
        max(offsets),
    )
    print(
        "length difference (writes): median",
        statistics.median(lengths),
        "range",
        min(lengths),
        max(lengths),
        "equal",
        sum(1 for d in lengths if d == 0),
    )
    return 0 if value_errors == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
