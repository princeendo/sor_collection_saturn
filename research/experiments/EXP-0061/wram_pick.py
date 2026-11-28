"""Reduce a per-frame work RAM trace (EXP-0061).

Reads 64 KiB frames (``--wram-trace`` of step_core or run_mdrt, usually
through a FIFO) and writes one line per frame: the frame number, work RAM
``$FFA514``-``$FFA533`` in hex (the sound driver's sample channel block,
with ``$FFA52D`` at offset ``$19``), and a CRC-32 of work RAM outside the
sound driver's area ``$FFA000``-``$FFA9FF``, with the stack area
``$FFFE00``-``$FFFFFF`` also left out.

Usage: python wram_pick.py TRACE OUT
"""

import sys
import zlib

FRAME = 0x10000


def main() -> int:
    src, dst = sys.argv[1], sys.argv[2]
    with open(src, "rb") as f, open(dst, "w") as o:
        n = 0
        while True:
            b = f.read(FRAME)
            if len(b) < FRAME:
                break
            n += 1
            rest = zlib.crc32(b[0xAA00:0xFE00], zlib.crc32(b[:0xA000]))
            o.write(f"{n} {b[0xA514:0xA534].hex()} {rest:08x}\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
