"""Pack the launcher's covers, UI art and gallery pages: /GALLERY/*.PAK (M1.1).

    python -m tools.pack.pack_gallery OUT_DIR [--art local/art]

Pictures come from the committed clean-room art (assets/launcher/), replaced
or joined by the user's own files under --art (untracked; its layout and the
memory budget are in assets/launcher/README.md). No such folder: the
clean-room art alone.

Both kinds of pack are SPAKs (spak.py; Saturn reader src/common/sat_spak.c),
with ids in place of cartridge addresses. In each index entry the "bytes it
takes in the cartridge" word holds a picture's size instead, width << 16 |
height, so sat_spak_entry() returns bytes and size together. The index fits
the file's first 2,048-byte sector and every entry's data starts on a sector:
read sector 0 into memory, check it with sat_spak_open_index(), then read only
the pictures needed from the disc. Pixels are big-endian RGB1555 as VDP1 takes
them: bit 15 set, blue 14-10, green 9-5, red 4-0; 0x0000 is transparent and
black is stored as 0x8421.

COVERS.PAK (KIND_COVERS), always built:
    edition_id << 4 | face   face 0 front 128 x 176, 1 spine 24 x 176,
                             2 back 128 x 176: rows of pixels, one texture.
                             All 8 editions (sat_bup.h) have all 3 faces.
                             Editions with the same picture have the same data
                             offset: nothing to load when switching.
    0x100  UI font: 96 glyphs, ASCII 32-127, 8 bytes each (1 bit a pixel, bit
           7 left). The size word is one glyph's, 8 x 8.
    0x101  icons: 16 x 16 textures of 512 bytes each, in the order of
           make_launcher_art.ICONS. The size word is one icon's.

GAL_SOR1.PAK, GAL_SOR2.PAK, GAL_SOR3.PAK (KIND_GALLERY), only for a title
with pages:
    page number from 0       the size word is the page's in pixels. The data is
                             its 64 x 64 tiles, row by row, 8,192 bytes (four
                             sectors) each: tile (tx, ty) starts at
                             8192 * (ty * ceil(width / 64) + tx). The last
                             column and row are filled up with 0x0000.
    A page is at most 384 x 576 or 576 x 384, 54 tiles, 432 KiB: a whole page
    fits VDP1 VRAM.
"""

from __future__ import annotations

import argparse
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from collections.abc import Sequence
from pathlib import Path

from tools.pack import spak
from tools.pack.rom_catalog import EDITIONS

REPO = Path(__file__).resolve().parents[2]
ASSETS = REPO / "assets" / "launcher"
SECTOR = 2048
FACES = (("", 128, 176), ("_SPINE", 24, 176), ("_BACK", 128, 176))
FONT_ID, ICONS_ID = 0x100, 0x101
TILE = 64
PAGE_LONG, PAGE_SHORT = 576, 384
MAX_PAGES = (SECTOR - spak.HEADER) // spak.ENTRY  # the index is one sector
MAX_SIDE = 8192
SUFFIXES = {".png", ".jpg", ".jpeg"}
SRGB = "/System/Library/ColorSync/Profiles/sRGB Profile.icc"
GAMES = ("SOR1", "SOR2", "SOR3")


def check_whole(path: Path, data: bytes) -> None:
    """sips decodes a damaged or cut-off file without an error, so look first."""
    if data[:8] == b"\x89PNG\r\n\x1a\n":
        at = 8
        while at + 12 <= len(data):
            size, kind = struct.unpack_from(">I4s", data, at)
            body = data[at + 4 : at + 8 + size]
            if data[at + 8 + size : at + 12 + size] != struct.pack(
                ">I", zlib.crc32(body)
            ):
                break
            if kind == b"IEND":
                return
            at += 12 + size
        raise ValueError(f"{path}: damaged or cut-off PNG")
    if data[:3] == b"\xff\xd8\xff":
        # In scan data FF is always followed by 00, so an end marker after the
        # last scan's start is the real one, not an embedded thumbnail's.
        if data.rfind(b"\xff\xd9") > data.rfind(b"\xff\xda") > 0:
            return
        raise ValueError(f"{path}: cut-off JPEG")
    raise ValueError(f"{path}: not a PNG or JPEG file")


def sips(path: Path, *args: str) -> str:
    # shortcut: needs macOS sips, use Pillow when a build must run elsewhere
    if shutil.which("sips") is None:
        raise ValueError("pack_gallery needs macOS (sips) to read pictures")
    run = subprocess.run(
        ["sips", *args], capture_output=True, text=True, check=False, errors="replace"
    )
    if run.returncode != 0:
        raise ValueError(f"{path}: cannot decode ({run.stderr.strip()})")
    return run.stdout


class Picture:
    """RGB1555 pixels, big-endian, row by row."""

    def __init__(self, width: int, height: int, data: bytes) -> None:
        self.width, self.height, self.data = width, height, data

    @property
    def size_word(self) -> int:
        return self.width << 16 | self.height


def read_bmp(path: Path, bmp: bytes) -> Picture:
    if bmp[:2] != b"BM":
        raise ValueError(f"{path}: this kind of picture is not supported")
    (start,) = struct.unpack_from("<I", bmp, 10)
    width, high, _, bits = struct.unpack_from("<iiHH", bmp, 18)
    if bits not in (24, 32):
        raise ValueError(f"{path}: {bits}-bit picture is not supported")
    height, step = abs(high), bits // 8
    stride = (width * step + 3) & ~3
    out = bytearray()
    for y in range(height):
        at = start + stride * (y if high < 0 else height - 1 - y)
        row = bmp[at : at + width * step]
        alpha = row[3::4] if step == 4 else b"\xff" * width
        for b, g, r, a in zip(
            row[::step], row[1::step], row[2::step], alpha, strict=True
        ):
            pixel = 0x8000 | b >> 3 << 10 | g >> 3 << 5 | r >> 3
            if a < 128:
                pixel = 0
            elif pixel == 0x8000:
                pixel = 0x8421
            out += pixel.to_bytes(2, "big")
    return Picture(width, height, bytes(out))


def load(path: Path, target: tuple[int, int] | None = None) -> Picture:
    """`path` at exactly `target` (width, height); None: a page, shrunk to fit
    the page limit, never enlarged."""
    if path.suffix.lower() not in SUFFIXES or not path.is_file():
        raise ValueError(f"{path}: only .png, .jpg and .jpeg files belong here")
    check_whole(path, path.read_bytes())
    info = sips(path, "-g", "pixelWidth", "-g", "pixelHeight", str(path))
    try:
        width, height = (int(line.split(":")[1]) for line in info.splitlines()[1:3])
    except (IndexError, ValueError):
        raise ValueError(f"{path}: cannot decode") from None
    if max(width, height) > MAX_SIDE:
        raise ValueError(
            f"{path}: {width} x {height} pixels, over the limit of {MAX_SIDE} a side"
        )
    if target is None:
        box = (PAGE_LONG, PAGE_SHORT) if width > height else (PAGE_SHORT, PAGE_LONG)
        k = min(1.0, box[0] / width, box[1] / height)
        target = max(1, round(width * k)), max(1, round(height * k))
    # Matching to sRGB also makes sips write true colour: it writes a
    # paletted picture as a BMP without its header.
    args = ["-m", SRGB, "-s", "format", "bmp"]
    if target != (width, height):
        args += ["-z", str(target[1]), str(target[0])]
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp) / "picture.bmp"
        sips(path, *args, str(path), "--out", str(out))
        picture = read_bmp(path, out.read_bytes())
    if (picture.width, picture.height) != target:
        raise ValueError(f"{path}: decoded to the wrong size")
    return picture


def files_in(folder: Path) -> list[Path]:
    """Everything but dot files, in name order; an absent folder is empty."""
    if not folder.exists():
        return []
    return sorted(
        (p for p in folder.iterdir() if not p.name.startswith(".")),
        key=lambda p: p.name,
    )


def cover_files(folder: Path) -> dict[str, Path]:
    """The folder's covers by upper-case stem (SOR2_JP_SPINE)."""
    titles = [*GAMES, *(name for name, *_ in EDITIONS)]
    allowed = {title + face for title in titles for face, _, _ in FACES}
    out: dict[str, Path] = {}
    for path in files_in(folder):
        stem = path.stem.upper()
        if stem not in allowed:
            raise ValueError(
                f"{path}: not a cover name (SOR1, SOR2_JP, ... with _spine or "
                "_back; assets/launcher/README.md)"
            )
        if stem in out:
            raise ValueError(f"{path}: {out[stem].name} is the same cover")
        out[stem] = path
    return out


def pack_covers(art: Path) -> bytes:
    sources = (cover_files(art / "covers"), cover_files(ASSETS / "covers"))
    loaded: dict[Path, Picture] = {}
    entries = []
    for name, edition, game, _ in EDITIONS:
        for face, (suffix, width, height) in enumerate(FACES):
            path = next(
                files[title + suffix]
                for files in sources
                for title in (name, f"SOR{game}")
                if title + suffix in files
            )
            if path not in loaded:
                loaded[path] = load(path, (width, height))
            p = loaded[path]
            entries.append(spak.Entry(edition << 4 | face, p.size_word, p.data))
    font = load(ASSETS / "font8x8.png", (128, 48)).data
    glyphs = bytes(
        sum(
            0x80 >> x
            for x in range(8)
            if font[2 * ((g // 16 * 8 + y) * 128 + g % 16 * 8 + x)] & 0x40
        )
        for g in range(96)
        for y in range(8)
    )
    entries.append(spak.Entry(FONT_ID, 8 << 16 | 8, glyphs))
    icons = load(ASSETS / "icons.png", (16, 256))
    entries.append(spak.Entry(ICONS_ID, 16 << 16 | 16, icons.data))
    return spak.build(spak.KIND_COVERS, 0, entries, SECTOR, SECTOR, share=True)


def tiles(page: Picture) -> bytes:
    columns = -(-page.width // TILE)
    stride = columns * TILE * 2
    pad = bytes(stride - page.width * 2)
    rows = [
        page.data[at : at + page.width * 2] + pad
        for at in range(0, len(page.data), page.width * 2)
    ]
    rows += [bytes(stride)] * (-page.height % TILE)
    return b"".join(
        row[tx * TILE * 2 : (tx + 1) * TILE * 2]
        for ty in range(0, len(rows), TILE)
        for tx in range(columns)
        for row in rows[ty : ty + TILE]
    )


def pack_pages(files: Sequence[Path]) -> bytes:
    if len(files) > MAX_PAGES:
        raise ValueError(f"{files[0].parent}: {len(files)} pages, over {MAX_PAGES}")
    entries = []
    for number, path in enumerate(files):
        page = load(path)
        entries.append(spak.Entry(number, page.size_word, tiles(page)))
    return spak.build(spak.KIND_GALLERY, 0, entries, SECTOR, SECTOR)


def build(art: Path) -> dict[str, bytes]:
    """File name -> bytes of every pack."""
    out = {}
    seen: dict[str, Path] = {}
    for folder in files_in(art / "gallery"):
        game = folder.name.upper()
        if game not in GAMES or not folder.is_dir() or game in seen:
            raise ValueError(f"{folder}: gallery/ holds the folders sor1, sor2, sor3")
        seen[game] = folder
        if pages := files_in(folder):
            out[f"GAL_{game}.PAK"] = pack_pages(pages)
    out["COVERS.PAK"] = pack_covers(art)
    return out


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Pack /GALLERY (M1.1).")
    parser.add_argument("out", type=Path)
    parser.add_argument("--art", type=Path, default=REPO / "local" / "art")
    args = parser.parse_args(argv)
    try:
        packs = build(args.art)
    except ValueError as exc:
        print(f"pack_gallery: {exc}", file=sys.stderr)
        return 1
    args.out.mkdir(parents=True, exist_ok=True)
    for name, blob in packs.items():
        (args.out / name).write_bytes(blob)
        count = len(spak.parse(blob).index)
        print(f"  GALLERY/{name:<14} {len(blob):8d} B, {count} entries")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
