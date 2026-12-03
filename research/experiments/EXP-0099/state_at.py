"""Decode run_mdrt --vdp-final (EXP-0099): the registers that shape the
planes, VSRAM, the line scroll words, the window; optionally the bounding
box of the pixels where a Saturn capture differs from the host picture.

    python state_at.py VDP.bin HOST.ppm [SATURN.ppm]
"""

from __future__ import annotations

import sys
from pathlib import Path

from tools.saturn.picture_compare import _pixel_differs
from tools.saturn.ppm_tools import read_ppm


def main(argv: list[str]) -> int:
    data = open(argv[1], "rb").read()
    reg = data[:24]
    vsram = [int.from_bytes(data[24 + 2 * i : 26 + 2 * i], "big") for i in range(40)]
    vram = data[24 + 80 + 128 :]
    hscb = (reg[13] & 0x3F) << 10
    print("reg 1=%02X 2=%02X 3=%02X 4=%02X 11=%02X 12=%02X 13=%02X 16=%02X 17=%02X 18=%02X"
          % tuple(reg[i] for i in (1, 2, 3, 4, 11, 12, 13, 16, 17, 18)))
    print("hscroll mode %d, vscroll %s" % (reg[11] & 3, "2-cell columns" if reg[11] & 4 else "whole screen"))
    print("vsram", " ".join("%03X" % v for v in vsram))
    words = [int.from_bytes(vram[hscb + 2 * i : hscb + 2 * i + 2], "big") & 0x3FF for i in range(448)]
    runs = []
    for y in range(224):
        pair = (words[2 * y], words[2 * y + 1])
        if runs and runs[-1][2] == pair:
            runs[-1][1] = y
        else:
            runs.append([y, y, pair])
    print("line scroll (lines: A B):", "; ".join("%d-%d: %03X %03X" % (a, b, *p) for a, b, p in runs[:40]),
          "..." if len(runs) > 40 else "")
    if len(argv) > 3:
        host = read_ppm(Path(argv[2]))
        sat = read_ppm(Path(argv[3]))
        pts = [(x, y) for y in range(host[1]) for x in range(host[0]) if _pixel_differs(host, sat, x, y, 0, 8)]
        if pts:
            xs = [p[0] for p in pts]
            ys = [p[1] for p in pts]
            print("differs: %d pixels, x %d-%d, y %d-%d" % (len(pts), min(xs), max(xs), min(ys), max(ys)))
            rows = {}
            for _, y in pts:
                rows[y] = rows.get(y, 0) + 1
            print("rows with differences:", " ".join("%d:%d" % (y, rows[y]) for y in sorted(rows)[:60]))
        else:
            print("differs: 0 pixels")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
