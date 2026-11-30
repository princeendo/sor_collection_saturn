"""Small helpers for frame captures (EXP-0081): PPM to PNG, and dark-screen checks.

    python -m tools.saturn.ppm_tools png IN.ppm OUT.png
    python -m tools.saturn.ppm_tools dark DIR [--threshold 0.6]

``dark`` prints, for every frame-NNNNNN.ppm in DIR, the share of near-black
pixels (each channel below 24) in the playfield below the status bar
(rows 40 to the bottom) and marks the frames above the threshold.
"""

from __future__ import annotations

import argparse
import struct
import sys
import zlib
from collections.abc import Sequence
from pathlib import Path

DARK = 24
TOP = 40


def read_ppm(path: Path) -> tuple[int, int, bytes]:
    data = path.read_bytes()
    fields: list[bytes] = []
    at = 0
    while len(fields) < 4:
        while data[at : at + 1].isspace():
            at += 1
        start = at
        while not data[at : at + 1].isspace():
            at += 1
        fields.append(data[start:at])
    if fields[0] != b"P6" or fields[3] != b"255":
        raise ValueError(f"{path}: not an 8-bit P6 PPM")
    width, height = int(fields[1]), int(fields[2])
    return width, height, data[at + 1 : at + 1 + 3 * width * height]


def write_png(path: Path, width: int, height: int, rgb: bytes) -> None:
    raw = b"".join(
        b"\0" + rgb[3 * width * y : 3 * width * (y + 1)] for y in range(height)
    )

    def chunk(kind: bytes, body: bytes) -> bytes:
        return (
            struct.pack(">I", len(body))
            + kind
            + body
            + struct.pack(">I", zlib.crc32(kind + body))
        )

    path.write_bytes(
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(raw, 6))
        + chunk(b"IEND", b"")
    )


def dark_share(width: int, height: int, rgb: bytes, top: int = TOP) -> float:
    region = rgb[3 * width * min(top, height) :]
    pixels = len(region) // 3
    if pixels == 0:
        return 0.0
    dark = sum(
        1
        for i in range(0, 3 * pixels, 3)
        if region[i] < DARK and region[i + 1] < DARK and region[i + 2] < DARK
    )
    return dark / pixels


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    png = sub.add_parser("png")
    png.add_argument("ppm", type=Path)
    png.add_argument("png", type=Path)
    dark = sub.add_parser("dark")
    dark.add_argument("dir", type=Path)
    dark.add_argument("--threshold", type=float, default=0.6)
    args = parser.parse_args(argv)
    if args.command == "png":
        write_png(args.png, *read_ppm(args.ppm))
        return 0
    for path in sorted(args.dir.glob("frame-*.ppm")):
        share = dark_share(*read_ppm(path))
        mark = "  DARK" if share > args.threshold else ""
        sys.stdout.write(f"{path.name} {share:.3f}{mark}\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
