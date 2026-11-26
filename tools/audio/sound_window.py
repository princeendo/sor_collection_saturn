"""Pack a window of a run_mdrt --sound-log for the Saturn audio benchmark.

Input lines are "MCLK PORT VALUE" (EXP-0028). The output starts with
"SND1", the first and last frame, the preamble count and the event count
(big-endian 32-bit words), then 32-bit big-endian records:

    bits 31..12  output sample index from the window start (clock / 144)
    bits 10..8   port: 0-3 YM2612, 4 SN76489, 5 DAC sample
    bits  7..0   value

The preamble holds, at sample 0, the last address/data pair written to each
YM2612 register and the last PSG bytes before the window, so the chip starts
configured as the game left it. Envelopes in progress are not carried over.
"""

from __future__ import annotations

import argparse
import struct
import sys
from collections.abc import Iterable, Sequence
from pathlib import Path

FRAME_MCLK = 262 * 3420
SAMPLE_MCLK = 7 * 144
MAX_INDEX = (1 << 20) - 1


def parse(lines: Iterable[str]) -> list[tuple[int, int, int]]:
    events = []
    for line in lines:
        mclk, port, value = line.split()
        events.append((int(mclk), int(port), int(value, 16)))
    return events


def preamble(events: Sequence[tuple[int, int, int]]) -> list[tuple[int, int]]:
    """Port writes that set each register to its last value, in order."""
    address = {0: 0, 2: 0}
    regs: dict[tuple[int, int], int] = {}
    psg: dict[int, int] = {}
    psg_latch = 0
    for _, port, value in events:
        if port in (0, 2):
            address[port] = value
        elif port in (1, 3):
            regs[(port - 1, address[port - 1])] = value
        elif port == 4:
            if value & 0x80:
                psg_latch = (value >> 4) & 7
                psg[psg_latch] = value
                psg.pop(psg_latch + 8, None)
            else:
                psg[psg_latch + 8] = value
        elif port == 5:
            regs[(0, 0x2A)] = value
    out: list[tuple[int, int]] = []
    for (part, reg), value in sorted(regs.items()):
        if reg == 0x28:
            continue  # key-on state is not carried over
        out += [(part, reg), (part + 1, value)]
    for key in sorted(k for k in psg if k < 8):
        out.append((4, psg[key]))
        if key + 8 in psg:
            out.append((4, psg[key + 8]))
    return out


def pack(events: Sequence[tuple[int, int, int]], first: int, last: int) -> bytes:
    start = (first - 1) * FRAME_MCLK
    end = last * FRAME_MCLK
    before = [e for e in events if e[0] < start]
    inside = [e for e in events if start <= e[0] < end]
    pre = preamble(before)
    records = [(0, port, value) for port, value in pre]
    for mclk, port, value in inside:
        index = (mclk - start) // SAMPLE_MCLK
        if index > MAX_INDEX:
            raise ValueError("window too long for 20-bit sample indexes")
        records.append((index, port, value))
    body = b"".join(
        struct.pack(">I", (index << 12) | (port << 8) | value)
        for index, port, value in records
    )
    header = b"SND1" + struct.pack(
        ">IIII", first, last, len(pre), len(records) - len(pre)
    )
    return header + body


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("log", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("first", type=int)
    parser.add_argument("last", type=int)
    args = parser.parse_args(argv)
    try:
        with args.log.open(encoding="ascii") as handle:
            data = pack(parse(handle), args.first, args.last)
    except (OSError, ValueError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1
    args.out.write_bytes(data)
    count = (len(data) - 20) // 4
    print(
        f"{args.out}: frames {args.first}-{args.last}, "
        f"{count} records, {len(data)} bytes"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
