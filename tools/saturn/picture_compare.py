"""Compare a host-rendered Genesis frame with a Saturn capture (EXP-0097).

The host frame (run_mdrt PPM, 320x224) has 8-bit channels from the Genesis's
3-bit levels (md_render.c); the Saturn capture (Mednafen, unscaled, PPM) has
8-bit channels from 5-bit levels, with the picture at some offset inside a
larger frame. Both are compared as 5-bit levels: the host's 3-bit level
mapped as the port maps colors (k_3to5 in saturn/port/saturn_video.c), the
Saturn's channel shifted down by three.

    python -m tools.saturn.picture_compare HOST.ppm SATURN.ppm \
        [--offset X,Y | --find-offset] [--diff OUT.png]

prints "mismatched <n> of <total> at offset X,Y".
"""

from __future__ import annotations

import argparse
import sys
from collections.abc import Sequence
from pathlib import Path

from tools.saturn.ppm_tools import read_ppm, write_png

Image = tuple[int, int, bytes]

HOST_LUT = (0, 36, 73, 109, 146, 182, 219, 255)
K_3TO5 = (0, 4, 9, 13, 18, 22, 27, 31)
_HOST_TO_5 = {v: K_3TO5[i] for i, v in enumerate(HOST_LUT)}


def saturn_level(v8: int) -> int:
    """A Mednafen 8-bit channel as the Saturn's 5-bit level."""
    return v8 >> 3


def host_level(v8: int) -> int:
    """A host 8-bit channel (a Genesis 3-bit level) as the port's 5-bit level."""
    return _HOST_TO_5[v8]


def _pixel_differs(
    host: Image, saturn: Image, x: int, y: int, ox: int, oy: int
) -> bool:
    hw, _, hrgb = host
    sw, sh, srgb = saturn
    sx, sy = x + ox, y + oy
    if not (0 <= sx < sw and 0 <= sy < sh):
        return True
    h = 3 * (y * hw + x)
    s = 3 * (sy * sw + sx)
    return any(_HOST_TO_5[hrgb[h + c]] != srgb[s + c] >> 3 for c in range(3))


def compare(host: Image, saturn: Image, offset: tuple[int, int]) -> int:
    """Host pixels whose Saturn pixel at host position + offset differs."""
    hw, hh, _ = host
    ox, oy = offset
    return sum(
        _pixel_differs(host, saturn, x, y, ox, oy) for y in range(hh) for x in range(hw)
    )


def find_offset(host: Image, saturn: Image, radius: int = 24) -> tuple[int, int]:
    """The offset of the host picture inside the Saturn frame with the
    fewest mismatches: a coarse search on every 7th pixel, then exact
    counts for the best few."""
    hw, hh, _ = host
    sw, sh, _ = saturn
    cands = [
        (ox, oy)
        for oy in range(0, min(radius, sh - hh) + 1)
        for ox in range(0, min(radius, sw - hw) + 1)
    ]

    def sampled(off: tuple[int, int]) -> int:
        return sum(
            _pixel_differs(host, saturn, x, y, off[0], off[1])
            for y in range(3, hh, 7)
            for x in range(3, hw, 7)
        )

    best = sorted(cands, key=sampled)[:4]
    return min(best, key=lambda off: (compare(host, saturn, off), off))


def diff_image(host: Image, saturn: Image, offset: tuple[int, int]) -> bytes:
    """The host frame darkened, with mismatched pixels red."""
    hw, hh, hrgb = host
    out = bytearray(v // 3 for v in hrgb)
    for y in range(hh):
        for x in range(hw):
            if _pixel_differs(host, saturn, x, y, offset[0], offset[1]):
                out[3 * (y * hw + x) : 3 * (y * hw + x) + 3] = b"\xff\x00\x00"
    return bytes(out)


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    parser.add_argument("host", type=Path)
    parser.add_argument("saturn", type=Path)
    where = parser.add_mutually_exclusive_group(required=True)
    where.add_argument("--offset", help="X,Y of the host picture in the Saturn frame")
    where.add_argument("--find-offset", action="store_true")
    parser.add_argument("--diff", type=Path, help="write a PNG with mismatches in red")
    args = parser.parse_args(argv)
    host = read_ppm(args.host)
    saturn = read_ppm(args.saturn)
    if args.find_offset:
        offset = find_offset(host, saturn)
    else:
        x, y = (int(v) for v in args.offset.split(","))
        offset = (x, y)
    n = compare(host, saturn, offset)
    print(f"mismatched {n} of {host[0] * host[1]} at offset {offset[0]},{offset[1]}")
    if args.diff is not None:
        write_png(args.diff, host[0], host[1], diff_image(host, saturn, offset))
    return 0


if __name__ == "__main__":
    sys.exit(main())
