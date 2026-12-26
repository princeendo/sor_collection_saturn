"""Sync, generate, and validate curated showcase media under ``site/media/``.

Web-sized box covers are resized from ``local/art/covers/`` when present
(falling back to committed clean-room covers in ``assets/launcher/covers/`` on
clean checkouts). Authentic Sega Saturn backgrounds, title logos, fighter
sprites, portraits, and hub icons are built using only the Python standard
library and ``ffmpeg``.

Usage:
    ./invenv.sh python -m tools.site.build_media --sync-covers --build-art --check
    ./invenv.sh python -m tools.site.build_media --check
"""

from __future__ import annotations

import argparse
import shutil
import struct
import subprocess
import sys
import zlib
from pathlib import Path

from tools.pack import make_launcher_art as mla

REPO_ROOT = Path(__file__).resolve().parents[2]
ASSETS_COVERS = REPO_ROOT / "assets" / "launcher" / "covers"
LOCAL_COVERS = REPO_ROOT / "local" / "art" / "covers"
ASSETS_ICONS = REPO_ROOT / "assets" / "launcher" / "icons.png"
BUILD_DIR = REPO_ROOT / "build"

SITE_DIR = REPO_ROOT / "site"
MEDIA_DIR = SITE_DIR / "media"
COVERS_DIR = MEDIA_DIR / "covers"
SHOTS_DIR = MEDIA_DIR / "shots"
CLIPS_DIR = MEDIA_DIR / "clips"
ART_DIR = MEDIA_DIR / "art"
FIGHTERS_DIR = MEDIA_DIR / "fighters"

COVER_SOURCES: dict[str, tuple[str, int, int]] = {
    "SOR1.png": ("SOR1_USA.png", 384, 528),
    "SOR1_spine.png": ("SOR1_USA_spine.png", 72, 528),
    "SOR1_back.png": ("SOR1_USA_back.png", 384, 528),
    "SOR1_JP.png": ("SOR1_JP.png", 384, 528),
    "SOR1_JP_spine.png": ("SOR1_JP_spine.png", 72, 528),
    "SOR2.png": ("SOR2_USA.png", 384, 528),
    "SOR2_spine.png": ("SOR2_USA_spine.png", 72, 528),
    "SOR2_back.png": ("SOR2_USA_back.png", 384, 528),
    "SOR2_JP.png": ("SOR2_JP.png", 384, 528),
    "SOR2_JP_spine.png": ("SOR2_JP_spine.png", 72, 528),
    "SOR3.png": ("SOR3_USA.png", 384, 528),
    "SOR3_spine.png": ("SOR3_USA_spine.png", 72, 528),
    "SOR3_back.png": ("SOR3_USA_back.png", 384, 528),
    "SOR3_JP.png": ("SOR3_JP.png", 384, 528),
    "SOR3_JP_spine.png": ("SOR3_JP_spine.png", 72, 528),
}

COVER_FILES: tuple[str, ...] = tuple(COVER_SOURCES.keys())
MAX_COVER_BYTES = 512 * 1024

EXPECTED_ART_FILES: tuple[str, ...] = (
    "bg-cobble-tile.png",
    "bg-brick-tile.png",
    "bg-city-banner.png",
    "logo-collection.png",
    "logo-sor2.png",
    "logo-bk2.png",
    "icon-a.png",
    "icon-b.png",
    "icon-c.png",
    "icon-x.png",
    "icon-y.png",
    "icon-z.png",
    "icon-l.png",
    "icon-r.png",
    "icon-sound.png",
    "icon-gallery.png",
)

EXPECTED_FIGHTER_FILES: tuple[str, ...] = (
    "fighter-axel.png",
    "fighter-blaze.png",
    "fighter-max.png",
    "fighter-skate.png",
    "portrait-max.png",
    "portrait-axel.png",
    "portrait-blaze.png",
    "portrait-skate.png",
)

SATURN_SIZE = (320, 240)
MAX_CLIP_BYTES = 2 * 1024 * 1024

RGBA = tuple[int, int, int, int]
ImageRGBA = tuple[int, int, list[bytearray]]  # (width, height, rows of width*4 bytes)


# ---------------------------------------------------------------- pure PNG I/O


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


def _paeth(a: int, b: int, c: int) -> int:
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def decode_png_rgba(path: Path) -> ImageRGBA:
    """Decode an 8-bit non-interlaced RGB or RGBA PNG into RGBA rows."""
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"{path}: missing PNG signature")
    width = height = bit_depth = color_type = interlace = 0
    idat = bytearray()
    offset = 8
    while offset + 12 <= len(data):
        length, kind = struct.unpack_from(">I4s", data, offset)
        body = data[offset + 4 : offset + 8 + length]
        (crc,) = struct.unpack_from(">I", data, offset + 8 + length)
        if crc != (zlib.crc32(body) & 0xFFFFFFFF):
            raise ValueError(f"{path}: bad CRC in {kind.decode('latin-1')} chunk")
        if kind == b"IHDR":
            width, height, bit_depth, color_type, _, _, interlace = struct.unpack_from(
                ">IIBBBBB", body, 4
            )
        elif kind == b"IDAT":
            idat += body[4:]
        elif kind == b"IEND":
            break
        offset += 12 + length
    if bit_depth != 8 or color_type not in (2, 6) or interlace != 0:
        raise ValueError(
            f"{path}: unsupported PNG format (depth={bit_depth}, "
            f"type={color_type}, interlace={interlace})"
        )
    bpp = 4 if color_type == 6 else 3
    stride = width * bpp
    raw = zlib.decompress(idat)
    prev = bytearray(stride)
    rows: list[bytearray] = []
    pos = 0
    for _ in range(height):
        flt = raw[pos]
        pos += 1
        cur = bytearray(raw[pos : pos + stride])
        pos += stride
        if flt == 1:
            for i in range(bpp, stride):
                cur[i] = (cur[i] + cur[i - bpp]) & 0xFF
        elif flt == 2:
            for i in range(stride):
                cur[i] = (cur[i] + prev[i]) & 0xFF
        elif flt == 3:
            for i in range(stride):
                left = cur[i - bpp] if i >= bpp else 0
                cur[i] = (cur[i] + ((left + prev[i]) >> 1)) & 0xFF
        elif flt == 4:
            for i in range(stride):
                left = cur[i - bpp] if i >= bpp else 0
                up = prev[i]
                ul = prev[i - bpp] if i >= bpp else 0
                cur[i] = (cur[i] + _paeth(left, up, ul)) & 0xFF
        elif flt != 0:
            raise ValueError(f"{path}: unknown PNG filter {flt}")
        prev = cur
        if bpp == 4:
            rows.append(cur)
        else:
            out = bytearray(width * 4)
            out[0::4] = cur[0::3]
            out[1::4] = cur[1::3]
            out[2::4] = cur[2::3]
            out[3::4] = b"\xff" * width
            rows.append(out)
    return width, height, rows


def _chunk(kind: bytes, data: bytes) -> bytes:
    crc = zlib.crc32(kind + data) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", crc)


def encode_png_rgba(img: ImageRGBA, path: Path) -> None:
    """Write an 8-bit RGBA PNG (or RGB PNG if every pixel is fully opaque)."""
    width, height, rows = img
    opaque = all(row[i] == 255 for row in rows for i in range(3, width * 4, 4))
    color_type = 2 if opaque else 6
    raw = bytearray()
    for row in rows:
        raw.append(0)
        if opaque:
            rgb = bytearray(width * 3)
            rgb[0::3] = row[0::4]
            rgb[1::3] = row[1::4]
            rgb[2::3] = row[2::4]
            raw += rgb
        else:
            raw += row
    ihdr = struct.pack(">IIBBBBB", width, height, 8, color_type, 0, 0, 0)
    png = (
        b"\x89PNG\r\n\x1a\n"
        + _chunk(b"IHDR", ihdr)
        + _chunk(b"IDAT", zlib.compress(raw, level=9))
        + _chunk(b"IEND", b"")
    )
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)


def _crop(img: ImageRGBA, x0: int, y0: int, x1: int, y1: int) -> ImageRGBA:
    _, _, rows = img
    w = x1 - x0
    out = [bytearray(rows[y][x0 * 4 : x1 * 4]) for y in range(y0, y1)]
    return w, y1 - y0, out


def _scale_nn(img: ImageRGBA, factor: int) -> ImageRGBA:
    w, h, rows = img
    nw, nh = w * factor, h * factor
    out: list[bytearray] = []
    for row in rows:
        scaled = bytearray(nw * 4)
        for x in range(w):
            px = row[x * 4 : (x + 1) * 4]
            for k in range(factor):
                dst = (x * factor + k) * 4
                scaled[dst : dst + 4] = px
        for _ in range(factor):
            out.append(bytearray(scaled))
    return nw, nh, out


def _key_rgb(img: ImageRGBA, key: tuple[int, int, int]) -> ImageRGBA:
    w, h, rows = img
    kr, kg, kb = key
    out: list[bytearray] = []
    for row in rows:
        nr = bytearray(row)
        for x in range(w):
            i = x * 4
            if nr[i] == kr and nr[i + 1] == kg and nr[i + 2] == kb:
                nr[i] = nr[i + 1] = nr[i + 2] = nr[i + 3] = 0
        out.append(nr)
    return w, h, out


def _trim_alpha(img: ImageRGBA, pad: int = 0) -> ImageRGBA:
    w, h, rows = img
    min_x, min_y, max_x, max_y = w, h, -1, -1
    for y in range(h):
        row = rows[y]
        for x in range(w):
            if row[x * 4 + 3] != 0:
                if x < min_x:
                    min_x = x
                if x > max_x:
                    max_x = x
                if y < min_y:
                    min_y = y
                if y > max_y:
                    max_y = y
    if max_x < min_x:
        raise ValueError("Cannot trim fully transparent image")
    cropped = _crop(img, min_x, min_y, max_x + 1, max_y + 1)
    if pad == 0:
        return cropped
    cw, ch, crows = cropped
    nw, nh = cw + pad * 2, ch + pad * 2
    out = [bytearray(nw * 4) for _ in range(nh)]
    for y in range(ch):
        out[y + pad][pad * 4 : (pad + cw) * 4] = crows[y]
    return nw, nh, out


def _tile(img: ImageRGBA, reps_x: int, reps_y: int) -> ImageRGBA:
    w, h, rows = img
    nw, nh = w * reps_x, h * reps_y
    out: list[bytearray] = []
    for _ in range(reps_y):
        for row in rows:
            out.append(bytearray(row * reps_x))
    return nw, nh, out


# --------------------------------------------------------------- art builders


def _rgb555_to_888(r5: int, g5: int, b5: int) -> tuple[int, int, int]:
    return (r5 << 3 | r5 >> 2, g5 << 3 | g5 >> 2, b5 << 3 | b5 >> 2)


def _next_rand(state: int) -> tuple[int, int]:
    state = (state * 1103515245 + 12345) & 0xFFFFFFFF
    return state, (state >> 16) & 0x7FFF


def _build_city_banner() -> ImageRGBA:
    """Port ``src/launcher/ui_shelf.c`` ``draw_city()`` at exact 512x224, then 2x."""
    w, h = 512, 224
    city_rows = 17
    ground = 8 * city_rows  # 136

    pals: list[list[tuple[int, int, int]]] = [
        [
            _rgb555_to_888(1, 1, 3),
            _rgb555_to_888(26, 20, 8),
            _rgb555_to_888(27, 5, 18),
            _rgb555_to_888(22, 22, 28),
        ],
        [
            _rgb555_to_888(4, 3, 9),
            _rgb555_to_888(13, 10, 9),
            _rgb555_to_888(6, 12, 18),
            _rgb555_to_888(22, 22, 28),
        ],
        [
            _rgb555_to_888(2, 2, 5),
            _rgb555_to_888(10, 7, 5),
            _rgb555_to_888(13, 3, 11),
            (0, 0, 0),
        ],
        [
            _rgb555_to_888(3, 2, 7),
            _rgb555_to_888(6, 5, 6),
            _rgb555_to_888(3, 6, 10),
            (0, 0, 0),
        ],
    ]

    seed = 1991
    cells: list[list[list[int]]] = []
    for n in range(11):
        fill = 0 if n in (0, 10) else 1
        px = [[fill] * 8 for _ in range(8)]
        if n == 10:
            px[3][4] = 4
        elif n >= 2:
            for idx in range(4):
                seed, r = _next_rand(seed)
                v = r % 8
                colour = 2 if v < 3 else 3 if v == 3 else 1
                for dy in range(2):
                    py = 1 + 4 * (idx // 2) + dy
                    px0 = 1 + 4 * (idx % 2)
                    px[py][px0] = colour
                    px[py][px0 + 1] = colour
        cells.append(px)

    # Back-screen line colours matching draw_city().
    back: list[tuple[int, int, int]] = []
    for y in range(h):
        if y < ground:
            back.append(
                _rgb555_to_888(
                    1 + y * 9 // ground,
                    1 + y * 3 // ground,
                    6 + y * 6 // ground,
                )
            )
        else:
            back.append(
                _rgb555_to_888(
                    5 - (y - ground) // 22,
                    2,
                    8 - (y - ground) // 18,
                )
            )

    rows = [bytearray(w * 4) for _ in range(h)]
    for y in range(h):
        br, bg, bb = back[y]
        row = rows[y]
        for x in range(w):
            i = x * 4
            row[i] = br
            row[i + 1] = bg
            row[i + 2] = bb
            row[i + 3] = 255

    near_top, far_top, near_left, far_left = 10, 6, 0, 0
    for c in range(64):
        if near_left == 0:
            seed, r = _next_rand(seed)
            near_top = 9 + r % 7
            seed, r = _next_rand(seed)
            near_left = 2 + r % 4
        near_left -= 1
        if far_left == 0:
            seed, r = _next_rand(seed)
            far_top = 5 + r % 7
            seed, r = _next_rand(seed)
            far_left = 1 + r % 4
        far_left -= 1
        for r_idx in range(64):
            wet = r_idx >= city_rows
            up = 2 * city_rows - 1 - r_idx if wet else r_idx
            cell_id, pal_id = 0, 0
            if r_idx >= city_rows + 9:
                cell_id = 0
            elif up >= near_top:
                cell_id = 2 + (c * 5 + up * 3) % 8
            elif up >= far_top:
                cell_id = 2 + (c * 3 + up * 7) % 8
                pal_id = 1
            elif not wet:
                seed, rv = _next_rand(seed)
                if rv % 9 == 0:
                    cell_id = 10
            if r_idx >= 28 or cell_id == 0:
                continue
            cell = cells[cell_id]
            pal = pals[pal_id + 2 if wet else pal_id]
            for py in range(8):
                sy = 7 - py if wet else py
                dst_y = r_idx * 8 + py
                row = rows[dst_y]
                for px_x in range(8):
                    ci = cell[sy][px_x]
                    if ci == 0:
                        continue
                    cr, cg, cb = pal[ci - 1]
                    i = (c * 8 + px_x) * 4
                    row[i] = cr
                    row[i + 1] = cg
                    row[i + 2] = cb
                    row[i + 3] = 255
    return _scale_nn((w, h, rows), 2)


def _extract_franchise_logo(src_path: Path) -> ImageRGBA:
    """Extract painted STREETS OF RAGE logo from ``local/art/covers/SOR1_USA.png``."""
    src = decode_png_rgba(src_path)
    cropped = _crop(src, 18, 602, 548, 718)
    w, h, rows = cropped
    out: list[bytearray] = []
    for row in rows:
        nr = bytearray(w * 4)
        for x in range(w):
            i = x * 4
            r, g, b = row[i], row[i + 1], row[i + 2]
            mx = max(r, g, b)
            mn = min(r, g, b)
            chroma = mx - mn
            if chroma < 18 and mx < 96:
                continue
            if mn >= 96 or chroma >= 56:
                nr[i], nr[i + 1], nr[i + 2], nr[i + 3] = r, g, b, 255
            else:
                alpha = (chroma - 18) * 255 // 38
                nr[i] = min(255, r * 255 // max(alpha, 1))
                nr[i + 1] = min(255, g * 255 // max(alpha, 1))
                nr[i + 2] = min(255, b * 255 // max(alpha, 1))
                nr[i + 3] = alpha
        out.append(nr)
    return _trim_alpha((w, h, out), pad=4)


def _build_collection_logo() -> ImageRGBA:
    """Painted STREETS OF RAGE logo from local cover art, or clean-room fallback."""
    sor1_cover = LOCAL_COVERS / "SOR1_USA.png"
    if sor1_cover.is_file():
        return _extract_franchise_logo(sor1_cover)
    canvas = mla.Canvas(320, 102, mla.KEY)
    edge = (8, 12, 36)
    flame = mla.bands((255, 244, 112), (240, 96, 24), 8, 52, 7)
    ice = mla.bands((248, 252, 255), (56, 200, 248), 52, 92, 6)
    mla.title(canvas, "STREETS", (18, 10, 286, 44), flame, edge, lean=9, rise=5)
    mla.title(canvas, "OF", (26, 60, 62, 28), (255, 216, 48), edge, lean=5, rise=2)
    mla.title(canvas, "RAGE", (102, 54, 198, 40), ice, edge, lean=9, rise=4)
    grid = canvas.pixels()
    rows: list[bytearray] = []
    for line in grid:
        row = bytearray(canvas.w * 4)
        for x, (r, g, b) in enumerate(line):
            if (r, g, b) == mla.KEY:
                continue
            i = x * 4
            row[i] = r
            row[i + 1] = g
            row[i + 2] = b
            row[i + 3] = 255
        rows.append(row)
    return _scale_nn(_trim_alpha((canvas.w, canvas.h, rows), pad=3), 2)


def _build_icons() -> None:
    """Slice 16x16 Saturn icons from assets/launcher/icons.png at 2x."""
    strip = decode_png_rgba(ASSETS_ICONS)
    icon_map: tuple[tuple[int, str], ...] = (
        (0, "icon-a.png"),
        (1, "icon-b.png"),
        (2, "icon-c.png"),
        (3, "icon-x.png"),
        (4, "icon-y.png"),
        (5, "icon-z.png"),
        (6, "icon-l.png"),
        (7, "icon-r.png"),
        (12, "icon-sound.png"),
        (13, "icon-gallery.png"),
    )
    for idx, name in icon_map:
        icon = _crop(strip, 0, idx * 16, 16, (idx + 1) * 16)
        encode_png_rgba(_scale_nn(icon, 2), ART_DIR / name)


def build_art() -> bool:
    """Generate art and fighter sprites. Returns False if build/ captures absent."""
    ART_DIR.mkdir(parents=True, exist_ok=True)
    FIGHTERS_DIR.mkdir(parents=True, exist_ok=True)

    # Always build launcher art (extract painted logo when local cover exists).
    encode_png_rgba(_build_city_banner(), ART_DIR / "bg-city-banner.png")
    logo_path = ART_DIR / "logo-collection.png"
    if (LOCAL_COVERS / "SOR1_USA.png").is_file() or not logo_path.is_file():
        encode_png_rgba(_build_collection_logo(), logo_path)
    _build_icons()

    src_bar = BUILD_DIR / "jpn" / "pic" / "saturn-3000.png"
    src_sor2_title = BUILD_DIR / "m22b" / "death-evidence" / "nohold-saturn-45000.png"
    src_bk2_title = BUILD_DIR / "jpn" / "pic" / "saturn-1000.png"
    src_sel_us = BUILD_DIR / "m22b" / "rendbench-af" / "run2" / "saturn-1500.png"
    src_sel_jp_max = BUILD_DIR / "jpn" / "sel" / "jp-1500.png"
    src_sel_jp_skate = BUILD_DIR / "jpn" / "sel" / "s-jp-1500.png"
    src_sel_eu_skate = BUILD_DIR / "jpn" / "sel" / "s-eu-1500.png"

    saturn_sources = (
        src_bar,
        src_sor2_title,
        src_bk2_title,
        src_sel_us,
        src_sel_jp_max,
        src_sel_jp_skate,
        src_sel_eu_skate,
    )
    if not all(p.is_file() for p in saturn_sources):
        print("Skipping build/-sourced Saturn art extraction (build/ captures absent)")
        return False

    # Seamless 64x64 Stage 1 background tiles (2x nearest-neighbor from 16x8 tiles).
    bar_img = decode_png_rgba(src_bar)
    cobble = _scale_nn(_tile(_crop(bar_img, 144, 160, 160, 168), 2, 4), 2)
    brick = _scale_nn(_tile(_crop(bar_img, 224, 68, 240, 76), 2, 4), 2)
    encode_png_rgba(cobble, ART_DIR / "bg-cobble-tile.png")
    encode_png_rgba(brick, ART_DIR / "bg-brick-tile.png")

    # Transparent 2x Saturn title logos.
    sor2_logo = _trim_alpha(
        _key_rgb(_crop(decode_png_rgba(src_sor2_title), 20, 22, 300, 156), (0, 0, 0)),
        pad=4,
    )
    bk2_logo = _trim_alpha(
        _key_rgb(_crop(decode_png_rgba(src_bk2_title), 14, 26, 318, 156), (0, 0, 0)),
        pad=4,
    )
    encode_png_rgba(_scale_nn(sor2_logo, 2), ART_DIR / "logo-sor2.png")
    encode_png_rgba(_scale_nn(bk2_logo, 2), ART_DIR / "logo-bk2.png")

    # Full-body transparent Saturn fighter sprites, bottom-aligned on one canvas.
    sel_us = decode_png_rgba(src_sel_us)
    sel_jp_max = decode_png_rgba(src_sel_jp_max)
    sel_jp_skate = decode_png_rgba(src_sel_jp_skate)
    sel_eu_skate = decode_png_rgba(src_sel_eu_skate)

    raw_fighters: list[tuple[str, ImageRGBA]] = [
        (
            "fighter-axel.png",
            _trim_alpha(_key_rgb(_crop(sel_us, 38, 146, 86, 234), (0, 0, 0))),
        ),
        (
            "fighter-blaze.png",
            _trim_alpha(_key_rgb(_crop(sel_us, 236, 146, 285, 234), (0, 0, 0))),
        ),
        (
            "fighter-max.png",
            _trim_alpha(_key_rgb(_crop(sel_jp_max, 26, 137, 96, 224), (0, 0, 0))),
        ),
        (
            "fighter-skate.png",
            _trim_alpha(_key_rgb(_crop(sel_jp_skate, 42, 148, 86, 224), (0, 0, 0))),
        ),
    ]
    cw = max(img[0] for _, img in raw_fighters) + 8
    ch = max(img[1] for _, img in raw_fighters) + 8
    for fname, sprite in raw_fighters:
        sw, sh, srows = sprite
        ox = (cw - sw) // 2
        oy = ch - 4 - sh
        out = [bytearray(cw * 4) for _ in range(ch)]
        for y in range(sh):
            out[oy + y][ox * 4 : (ox + sw) * 4] = srows[y]
        encode_png_rgba(_scale_nn((cw, ch, out), 3), FIGHTERS_DIR / fname)

    # Unobstructed 2x character-select portraits (64x64 inner+border -> 128x128).
    encode_png_rgba(
        _scale_nn(_crop(sel_eu_skate, 31, 39, 95, 104), 2),
        FIGHTERS_DIR / "portrait-max.png",
    )
    encode_png_rgba(
        _scale_nn(_crop(sel_jp_max, 95, 39, 159, 104), 2),
        FIGHTERS_DIR / "portrait-axel.png",
    )
    encode_png_rgba(
        _scale_nn(_crop(sel_jp_max, 159, 39, 223, 104), 2),
        FIGHTERS_DIR / "portrait-blaze.png",
    )
    encode_png_rgba(
        _scale_nn(_crop(sel_jp_max, 223, 39, 287, 104), 2),
        FIGHTERS_DIR / "portrait-skate.png",
    )
    return True


def _resize_cover(src: Path, dst: Path, width: int, height: int) -> None:
    """Resize a cover image smoothly via ffmpeg Lanczos into an optimized PNG."""
    cmd = [
        "ffmpeg",
        "-y",
        "-loglevel",
        "error",
        "-i",
        str(src),
        "-vf",
        f"scale={width}:{height}:flags=lanczos",
        "-pix_fmt",
        "rgb24",
        "-compression_level",
        "9",
        str(dst),
    ]
    subprocess.run(cmd, check=True)


def sync_covers() -> int:
    """Resize real covers from ``local/art/covers/`` into ``site/media/covers/``."""
    COVERS_DIR.mkdir(parents=True, exist_ok=True)
    has_local = LOCAL_COVERS.is_dir() and all(
        (LOCAL_COVERS / src_name).is_file() for src_name, _, _ in COVER_SOURCES.values()
    )
    if has_local:
        if shutil.which("ffmpeg") is None:
            raise RuntimeError("ffmpeg is required to resize local cover art")
        for dst_name, (src_name, width, height) in COVER_SOURCES.items():
            _resize_cover(LOCAL_COVERS / src_name, COVERS_DIR / dst_name, width, height)
        return len(COVER_SOURCES)

    if all((COVERS_DIR / name).is_file() for name in COVER_FILES):
        print(
            "local/art/covers/ absent; keeping existing site/media/covers/ PNGs",
            file=sys.stderr,
        )
        return 0

    copied = 0
    for name in COVER_FILES:
        src = ASSETS_COVERS / name
        if not src.is_file():
            raise FileNotFoundError(f"Missing clean-room cover: {src}")
        shutil.copyfile(src, COVERS_DIR / name)
        copied += 1
    return copied


def check_media() -> list[str]:
    """Verify covers, screenshots, clips, art tiles/logos, and fighter sprites."""
    errors: list[str] = []

    for name in COVER_FILES:
        dst = COVERS_DIR / name
        if not dst.is_file():
            errors.append(f"Missing cover in site/media/covers/: {name}")
            continue
        size = dst.stat().st_size
        if size == 0:
            errors.append(f"Empty cover in site/media/covers/: {name}")
            continue
        if size > MAX_COVER_BYTES:
            errors.append(
                f"site/media/covers/{name}: {size} B exceeds {MAX_COVER_BYTES} B limit"
            )
        try:
            read_png_info(dst)
        except ValueError as exc:
            errors.append(str(exc))

    for extra in sorted(COVERS_DIR.glob("*.png")) if COVERS_DIR.is_dir() else ():
        if extra.name not in COVER_FILES:
            errors.append(f"Unexpected cover file in site/media/covers/: {extra.name}")

    for folder, expected in (
        (ART_DIR, EXPECTED_ART_FILES),
        (FIGHTERS_DIR, EXPECTED_FIGHTER_FILES),
    ):
        for name in expected:
            path = folder / name
            if not path.is_file():
                errors.append(f"Missing asset: {path.relative_to(REPO_ROOT)}")
                continue
            try:
                read_png_info(path)
            except ValueError as exc:
                errors.append(str(exc))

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
        "--build-art",
        action="store_true",
        help="Build tiles, logos, icons, portraits, and fighter sprites",
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help="Validate site/media/ assets",
    )
    args = parser.parse_args(argv)
    if not (args.sync_covers or args.build_art or args.check):
        parser.error("specify --sync-covers, --build-art, and/or --check")
    if args.sync_covers:
        count = sync_covers()
        print(f"Synced {count} covers into site/media/covers/")
    if args.build_art:
        built_all = build_art()
        note = "all art" if built_all else "clean-room art only"
        print(f"Built {note} into site/media/art/ and site/media/fighters/")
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
