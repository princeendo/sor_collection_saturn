"""Sync and validate curated clean-room showcase media under ``site/media/``.

Clean-room covers are copied verbatim from ``assets/launcher/covers/`` (never
from untracked ``local/art/covers/``). Captured Sega Saturn screenshots
(``320x240`` native pixel resolution) and looping clips live under
``site/media/shots/`` and ``site/media/clips/``.

Usage:
    ./invenv.sh python -m tools.site.build_media --sync-covers
    ./invenv.sh python -m tools.site.build_media --check
"""

from __future__ import annotations

import argparse
import shutil
import struct
import sys
import zlib
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
ASSETS_COVERS = REPO_ROOT / "assets" / "launcher" / "covers"
SITE_DIR = REPO_ROOT / "site"
MEDIA_DIR = SITE_DIR / "media"
COVERS_DIR = MEDIA_DIR / "covers"
SHOTS_DIR = MEDIA_DIR / "shots"
CLIPS_DIR = MEDIA_DIR / "clips"

COVER_FILES: tuple[str, ...] = (
    "SOR1.png",
    "SOR1_spine.png",
    "SOR1_back.png",
    "SOR1_JP.png",
    "SOR1_JP_spine.png",
    "SOR2.png",
    "SOR2_spine.png",
    "SOR2_back.png",
    "SOR2_JP.png",
    "SOR2_JP_spine.png",
    "SOR3.png",
    "SOR3_spine.png",
    "SOR3_back.png",
    "SOR3_JP.png",
    "SOR3_JP_spine.png",
)

SATURN_SIZE = (320, 240)
MAX_CLIP_BYTES = 2 * 1024 * 1024


def read_png_info(path: Path) -> tuple[int, int]:
    """Validate PNG signature, chunk CRCs, and IEND; return ``(width, height)``."""
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"{path}: missing PNG signature")
    width = 0
    height = 0
    offset = 8
    while offset + 12 <= len(data):
        length, kind = struct.unpack_from(">I4s", data, offset)
        body = data[offset + 4 : offset + 8 + length]
        (crc,) = struct.unpack_from(">I", data, offset + 8 + length)
        if crc != (zlib.crc32(body) & 0xFFFFFFFF):
            raise ValueError(f"{path}: bad CRC in {kind.decode('latin-1')} chunk")
        if kind == b"IHDR":
            width, height = struct.unpack_from(">II", body, 4)
        if kind == b"IEND":
            if width <= 0 or height <= 0:
                raise ValueError(f"{path}: missing or invalid IHDR dimensions")
            return width, height
        offset += 12 + length
    raise ValueError(f"{path}: truncated PNG (missing IEND)")


def sync_covers() -> int:
    """Copy committed clean-room cover art into ``site/media/covers/``."""
    COVERS_DIR.mkdir(parents=True, exist_ok=True)
    copied = 0
    for name in COVER_FILES:
        src = ASSETS_COVERS / name
        if not src.is_file():
            raise FileNotFoundError(f"Missing clean-room cover: {src}")
        dst = COVERS_DIR / name
        shutil.copyfile(src, dst)
        copied += 1
    return copied


def check_media() -> list[str]:
    """Verify clean-room cover integrity, shot dimensions, and clip size bounds."""
    errors: list[str] = []

    for name in COVER_FILES:
        src = ASSETS_COVERS / name
        dst = COVERS_DIR / name
        if not dst.is_file():
            errors.append(f"Missing cover in site/media/covers/: {name}")
            continue
        if dst.read_bytes() != src.read_bytes():
            errors.append(f"Cover differs from clean-room assets/launcher/: {name}")

    for extra in sorted(COVERS_DIR.glob("*.png")) if COVERS_DIR.is_dir() else ():
        if extra.name not in COVER_FILES:
            errors.append(f"Unexpected cover file in site/media/covers/: {extra.name}")

    if not SHOTS_DIR.is_dir():
        errors.append("Missing directory: site/media/shots/")
    else:
        shots = sorted(SHOTS_DIR.glob("*.png"))
        if not shots:
            errors.append("No screenshots found in site/media/shots/")
        for shot in shots:
            try:
                dims = read_png_info(shot)
                if dims != SATURN_SIZE:
                    rel = shot.relative_to(REPO_ROOT)
                    errors.append(f"{rel}: expected {SATURN_SIZE}, got {dims}")
            except ValueError as exc:
                errors.append(str(exc))

    if CLIPS_DIR.is_dir():
        for clip in sorted(CLIPS_DIR.iterdir()):
            if not clip.is_file():
                continue
            size = clip.stat().st_size
            if size == 0:
                errors.append(f"{clip.relative_to(REPO_ROOT)}: empty clip file")
            elif size > MAX_CLIP_BYTES:
                rel = clip.relative_to(REPO_ROOT)
                errors.append(f"{rel}: {size} B exceeds {MAX_CLIP_BYTES} B limit")

    return errors


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument(
        "--sync-covers",
        action="store_true",
        help="Copy clean-room covers into site/media/covers/",
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help="Validate site/media/ covers, screenshots, and clips",
    )
    args = parser.parse_args(argv)
    if not args.sync_covers and not args.check:
        parser.error("specify --sync-covers and/or --check")
    if args.sync_covers:
        count = sync_covers()
        print(f"Synced {count} clean-room covers into site/media/covers/")
    if args.check:
        errors = check_media()
        if errors:
            for err in errors:
                print(f"ERROR: {err}", file=sys.stderr)
            return 1
        print("site/media/ check: PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
