"""Decode and summarize GENPLUS-GX 1.7.6 savestate buffers and files."""

from __future__ import annotations

import argparse
import json
import struct
from collections.abc import Sequence
from dataclasses import asdict, dataclass
from pathlib import Path

VERSION_PREFIX = b"GENPLUS-GX "
MIN_VERSION = (1, 7, 5)

OFFSET_VERSION = 0x00000
SIZE_VERSION = 16
OFFSET_WORK_RAM = 0x00010
SIZE_WORK_RAM = 0x10000
OFFSET_ZRAM = 0x10010
SIZE_ZRAM = 0x2000
OFFSET_ZSTATE = 0x12010
OFFSET_ZBANK = 0x12011
OFFSET_IO_REG = 0x12015
SIZE_IO_REG = 16
OFFSET_SAT = 0x12025
SIZE_SAT = 0x400
OFFSET_VRAM = 0x12425
SIZE_VRAM = 0x10000
OFFSET_CRAM = 0x22425
SIZE_CRAM = 0x80
OFFSET_VSRAM = 0x224A5
SIZE_VSRAM = 0x80
OFFSET_REG = 0x22525
SIZE_REG = 32
MIN_STATE_SIZE = OFFSET_REG + SIZE_REG

VRAM_WORD_COUNT = SIZE_VRAM // 2
VRAM_WORD_MASK = VRAM_WORD_COUNT - 1
VRAM_TILE_BYTES = 32
ZERO_TILE = b"\x00" * VRAM_TILE_BYTES
VSRAM_ACTIVE_WORDS = 40
CRAM_WORDS = 64
CRAM_COLORS_PER_LINE = 16
# vdp_ctrl.c packs 12-bit bus BGR (0x0EEE) into 9-bit BBBGGGRRR (0x01FF).
CRAM_PACKED_MASK = 0x01FF
MAX_HSCROLL_SAMPLES = 8

HSCROLL_MODES: dict[int, tuple[str, int]] = {
    0: ("full", 0x00),
    1: ("invalid_8line", 0x07),
    2: ("cell", 0xF8),
    3: ("line", 0xFF),
}
PLANE_DIMENSION_TABLE: dict[int, int] = {0: 32, 1: 64, 3: 128}


@dataclass(frozen=True)
class SpriteEntry:
    """Decoded sprite attribute entry from SAT cache and VRAM table."""

    index: int
    x: int
    y: int
    w_cells: int
    h_cells: int
    link: int
    priority: bool
    palette: int
    tile: int

    @property
    def w_px(self) -> int:
        return self.w_cells * 8

    @property
    def h_px(self) -> int:
        return self.h_cells * 8

    @property
    def cells(self) -> int:
        return self.w_cells * self.h_cells

    def is_visible(self, width: int, height: int) -> bool:
        return (
            self.x < width
            and self.x + self.w_px > 0
            and self.y < height
            and self.y + self.h_px > 0
        )


@dataclass(frozen=True)
class StateSummary:
    """Structured VDP, memory, and Z80 summary for one Genesis savestate."""

    version: str
    display_enabled: bool
    vint_enabled: bool
    hint_enabled: bool
    hint_counter: int
    dma_enabled: bool
    width: int
    height: int
    h40: bool
    interlace_mode: int
    shadow_highlight: bool
    hscroll_mode: str
    vscroll_mode: str
    plane_cols: int
    plane_rows: int
    ntab: int
    ntwb: int
    ntbb: int
    satb: int
    hscb: int
    window_h_reg: int
    window_v_reg: int
    window_active: bool
    distinct_hscroll_a: int
    distinct_hscroll_b: int
    sample_hscroll_a: tuple[int, ...]
    sample_hscroll_b: tuple[int, ...]
    distinct_vscroll_a: int
    distinct_vscroll_b: int
    nonzero_vram_tiles: int
    plane_a_unique_tiles: int
    plane_b_unique_tiles: int
    plane_a_high_prio_tiles: int
    plane_b_high_prio_tiles: int
    combined_bg_unique_tiles: int
    linked_sprites: int
    visible_sprites: int
    total_sprite_cells: int
    sprite_unique_tiles: int
    high_prio_sprites: int
    low_prio_sprites: int
    max_sprites_per_line: int
    max_sprite_pixels_per_line: int
    sprite_palettes_used: tuple[int, ...]
    cram_nonzero_per_line: tuple[int, int, int, int]
    cram_unique_nonzero_colors: int
    zstate: int
    zbank: int
    zram_nonzero_bytes: int
    work_ram_nonzero_bytes: int
    io_reg_0: int


def _parse_version(raw_header: bytes) -> str:
    if not raw_header.startswith(VERSION_PREFIX):
        raise ValueError(f"invalid Genesis Plus GX state header: {raw_header!r}")

    raw_text = raw_header.split(b"\x00", 1)[0]
    try:
        version_text = raw_text.decode("ascii").rstrip()
    except UnicodeDecodeError as error:
        raise ValueError(f"non-ASCII state header: {raw_header!r}") from error

    suffix = version_text[len(VERSION_PREFIX) :]
    parts = suffix.split(".")
    if len(parts) != 3 or not all(part.isascii() and part.isdigit() for part in parts):
        raise ValueError(f"invalid state version string: {version_text!r}")

    parsed = (int(parts[0]), int(parts[1]), int(parts[2]))
    if parsed < MIN_VERSION:
        raise ValueError(
            f"unsupported state version {version_text!r}; expected >= 1.7.5"
        )
    return version_text


def _analyze_hscroll(
    vram_words: tuple[int, ...],
    hscb: int,
    hscroll_mask: int,
    height: int,
) -> tuple[int, int, tuple[int, ...], tuple[int, ...]]:
    hscb_word = hscb >> 1
    values_a: list[int] = []
    values_b: list[int] = []
    for line in range(height):
        word_offset = (hscb_word + ((line & hscroll_mask) << 1)) & VRAM_WORD_MASK
        values_a.append(vram_words[word_offset] & 0x3FF)
        values_b.append(vram_words[(word_offset + 1) & VRAM_WORD_MASK] & 0x3FF)

    unique_a = dict.fromkeys(values_a)
    unique_b = dict.fromkeys(values_b)
    return (
        len(unique_a),
        len(unique_b),
        tuple(unique_a)[:MAX_HSCROLL_SAMPLES],
        tuple(unique_b)[:MAX_HSCROLL_SAMPLES],
    )


def _analyze_vsram(vsram: bytes) -> tuple[int, int]:
    words = struct.unpack_from(f"<{VSRAM_ACTIVE_WORDS}H", vsram)
    masked = [word & 0x7FF for word in words]
    return len(set(masked[0::2])), len(set(masked[1::2]))


def _analyze_nametable(
    vram_words: tuple[int, ...], base: int, cell_count: int
) -> tuple[set[int], int]:
    start_word = base >> 1
    unique_tiles: set[int] = set()
    high_prio_count = 0
    for index in range(cell_count):
        entry = vram_words[(start_word + index) & VRAM_WORD_MASK]
        unique_tiles.add(entry & 0x07FF)
        if entry & 0x8000:
            high_prio_count += 1
    return unique_tiles, high_prio_count


def _walk_sprites(
    sat: bytes, vram_words: tuple[int, ...], satb: int, max_sprites: int
) -> list[SpriteEntry]:
    sat_words = struct.unpack_from("<512H", sat)
    satb_word = satb >> 1
    sprites: list[SpriteEntry] = []
    visited: set[int] = set()
    idx = 0

    while idx < max_sprites and idx not in visited:
        visited.add(idx)
        w0 = sat_words[idx * 4]
        w1 = sat_words[idx * 4 + 1]
        ypos = w0 & 0x1FF
        size = (w1 >> 8) & 0x0F
        link = w1 & 0x7F

        vram_entry_word = satb_word + idx * 4
        attr = vram_words[(vram_entry_word + 2) & VRAM_WORD_MASK]
        xpos = vram_words[(vram_entry_word + 3) & VRAM_WORD_MASK] & 0x1FF

        sprites.append(
            SpriteEntry(
                index=idx,
                x=xpos - 128,
                y=ypos - 128,
                w_cells=((size >> 2) & 3) + 1,
                h_cells=(size & 3) + 1,
                link=link,
                priority=bool(attr & 0x8000),
                palette=(attr >> 13) & 3,
                tile=attr & 0x07FF,
            )
        )

        if link == 0 or link >= max_sprites or link in visited:
            break
        idx = link

    return sprites


def _analyze_sprites(
    sprites: Sequence[SpriteEntry], width: int, height: int
) -> tuple[int, int, int, int, int, int, int, int, tuple[int, ...]]:
    visible_sprites = 0
    total_cells = 0
    unique_tiles: set[int] = set()
    high_prio = 0
    low_prio = 0
    palettes: set[int] = set()

    line_counts = [0] * height
    line_pixels = [0] * height

    for sprite in sprites:
        if sprite.is_visible(width, height):
            visible_sprites += 1
        total_cells += sprite.cells
        if sprite.priority:
            high_prio += 1
        else:
            low_prio += 1
        palettes.add(sprite.palette)
        for offset in range(sprite.cells):
            unique_tiles.add((sprite.tile + offset) & 0x07FF)

        y_start = max(0, sprite.y)
        y_end = min(height, sprite.y + sprite.h_px)
        if y_start < y_end:
            w_px = sprite.w_px
            for sy in range(y_start, y_end):
                line_counts[sy] += 1
                line_pixels[sy] += w_px

    max_sprites_line = max(line_counts) if height > 0 else 0
    max_pixels_line = max(line_pixels) if height > 0 else 0
    return (
        len(sprites),
        visible_sprites,
        total_cells,
        len(unique_tiles),
        high_prio,
        low_prio,
        max_sprites_line,
        max_pixels_line,
        tuple(sorted(palettes)),
    )


def _analyze_cram(cram: bytes) -> tuple[tuple[int, int, int, int], int]:
    words = struct.unpack_from(f"<{CRAM_WORDS}H", cram)
    colors = [word & CRAM_PACKED_MASK for word in words]
    per_line = (
        sum(1 for c in colors[0:16] if c != 0),
        sum(1 for c in colors[16:32] if c != 0),
        sum(1 for c in colors[32:48] if c != 0),
        sum(1 for c in colors[48:64] if c != 0),
    )
    unique_nonzero = len({color for color in colors if color != 0})
    return per_line, unique_nonzero


def analyze_state_bytes(data: bytes | bytearray | memoryview) -> StateSummary:
    """Parse a raw GENPLUS-GX >= 1.7.5 state buffer into a StateSummary."""
    raw = bytes(data)
    if len(raw) < MIN_STATE_SIZE:
        raise ValueError(
            f"state buffer too small: got {len(raw)} bytes, "
            f"expected at least {MIN_STATE_SIZE} (0x{MIN_STATE_SIZE:X})"
        )

    version = _parse_version(raw[OFFSET_VERSION : OFFSET_VERSION + SIZE_VERSION])

    work_ram = raw[OFFSET_WORK_RAM : OFFSET_WORK_RAM + SIZE_WORK_RAM]
    zram = raw[OFFSET_ZRAM : OFFSET_ZRAM + SIZE_ZRAM]
    zstate = raw[OFFSET_ZSTATE]
    zbank = struct.unpack_from("<I", raw, OFFSET_ZBANK)[0]
    io_reg_0 = raw[OFFSET_IO_REG]
    sat = raw[OFFSET_SAT : OFFSET_SAT + SIZE_SAT]
    vram = raw[OFFSET_VRAM : OFFSET_VRAM + SIZE_VRAM]
    cram = raw[OFFSET_CRAM : OFFSET_CRAM + SIZE_CRAM]
    vsram = raw[OFFSET_VSRAM : OFFSET_VSRAM + SIZE_VSRAM]
    reg = raw[OFFSET_REG : OFFSET_REG + SIZE_REG]

    h40 = bool(reg[12] & 0x01)
    width = 320 if h40 else 256
    height = 240 if (reg[1] & 0x08) else 224
    hscroll_mode, hscroll_mask = HSCROLL_MODES[reg[11] & 0x03]
    vscroll_mode = "2cell" if (reg[11] & 0x04) else "full"
    plane_cols = PLANE_DIMENSION_TABLE.get(reg[16] & 0x03, 32)
    plane_rows = PLANE_DIMENSION_TABLE.get((reg[16] >> 4) & 0x03, 32)

    ntab = (reg[2] << 10) & 0xE000
    ntwb = ((reg[3] << 10) & 0xF000) if h40 else ((reg[3] << 10) & 0xF800)
    ntbb = (reg[4] << 13) & 0xE000
    satb = ((reg[5] << 9) & 0xFC00) if h40 else ((reg[5] << 9) & 0xFE00)
    hscb = (reg[13] << 10) & 0xFC00

    window_h_reg = reg[17]
    window_v_reg = reg[18]
    window_active = (window_h_reg & 0x1F) != 0 or (window_v_reg & 0x1F) != 0

    vram_words = struct.unpack_from(f"<{VRAM_WORD_COUNT}H", vram)
    distinct_hscroll_a, distinct_hscroll_b, sample_hscroll_a, sample_hscroll_b = (
        _analyze_hscroll(vram_words, hscb, hscroll_mask, height)
    )
    distinct_vscroll_a, distinct_vscroll_b = _analyze_vsram(vsram)

    nonzero_vram_tiles = sum(
        1
        for offset in range(0, SIZE_VRAM, VRAM_TILE_BYTES)
        if vram[offset : offset + VRAM_TILE_BYTES] != ZERO_TILE
    )
    cell_count = plane_cols * plane_rows
    plane_a_tiles, plane_a_high_prio = _analyze_nametable(vram_words, ntab, cell_count)
    plane_b_tiles, plane_b_high_prio = _analyze_nametable(vram_words, ntbb, cell_count)

    sprites = _walk_sprites(sat, vram_words, satb, 80 if h40 else 64)
    (
        linked_sprites,
        visible_sprites,
        total_sprite_cells,
        sprite_unique_tiles,
        high_prio_sprites,
        low_prio_sprites,
        max_sprites_per_line,
        max_sprite_pixels_per_line,
        sprite_palettes_used,
    ) = _analyze_sprites(sprites, width, height)

    cram_nonzero_per_line, cram_unique_nonzero_colors = _analyze_cram(cram)

    return StateSummary(
        version=version,
        display_enabled=bool(reg[1] & 0x40),
        vint_enabled=bool(reg[1] & 0x20),
        hint_enabled=bool(reg[0] & 0x10),
        hint_counter=reg[10],
        dma_enabled=bool(reg[1] & 0x10),
        width=width,
        height=height,
        h40=h40,
        interlace_mode=(reg[12] >> 1) & 0x03,
        shadow_highlight=bool(reg[12] & 0x08),
        hscroll_mode=hscroll_mode,
        vscroll_mode=vscroll_mode,
        plane_cols=plane_cols,
        plane_rows=plane_rows,
        ntab=ntab,
        ntwb=ntwb,
        ntbb=ntbb,
        satb=satb,
        hscb=hscb,
        window_h_reg=window_h_reg,
        window_v_reg=window_v_reg,
        window_active=window_active,
        distinct_hscroll_a=distinct_hscroll_a,
        distinct_hscroll_b=distinct_hscroll_b,
        sample_hscroll_a=sample_hscroll_a,
        sample_hscroll_b=sample_hscroll_b,
        distinct_vscroll_a=distinct_vscroll_a,
        distinct_vscroll_b=distinct_vscroll_b,
        nonzero_vram_tiles=nonzero_vram_tiles,
        plane_a_unique_tiles=len(plane_a_tiles),
        plane_b_unique_tiles=len(plane_b_tiles),
        plane_a_high_prio_tiles=plane_a_high_prio,
        plane_b_high_prio_tiles=plane_b_high_prio,
        combined_bg_unique_tiles=len(plane_a_tiles | plane_b_tiles),
        linked_sprites=linked_sprites,
        visible_sprites=visible_sprites,
        total_sprite_cells=total_sprite_cells,
        sprite_unique_tiles=sprite_unique_tiles,
        high_prio_sprites=high_prio_sprites,
        low_prio_sprites=low_prio_sprites,
        max_sprites_per_line=max_sprites_per_line,
        max_sprite_pixels_per_line=max_sprite_pixels_per_line,
        sprite_palettes_used=sprite_palettes_used,
        cram_nonzero_per_line=cram_nonzero_per_line,
        cram_unique_nonzero_colors=cram_unique_nonzero_colors,
        zstate=zstate,
        zbank=zbank,
        zram_nonzero_bytes=SIZE_ZRAM - zram.count(0),
        work_ram_nonzero_bytes=SIZE_WORK_RAM - work_ram.count(0),
        io_reg_0=io_reg_0,
    )


def analyze_state_file(path: Path) -> StateSummary:
    """Read and analyze a Genesis Plus GX .state file."""
    if not path.is_file():
        raise ValueError(f"not a regular file: {path}")
    return analyze_state_bytes(path.read_bytes())


def format_summary(summary: StateSummary, source: Path | None = None) -> str:
    """Format a StateSummary into a concise multi-line human report."""
    lines: list[str] = []
    if source is not None:
        lines.append(f"File: {source}")
    lines.extend(
        [
            f"State version: {summary.version}",
            (
                f"Display: {summary.width}x{summary.height} "
                f"({'H40' if summary.h40 else 'H32'}) "
                f"enabled={summary.display_enabled} "
                f"vint={summary.vint_enabled} "
                f"hint={summary.hint_enabled} (counter=0x{summary.hint_counter:02X}) "
                f"dma={summary.dma_enabled} "
                f"interlace={summary.interlace_mode} "
                f"s/h={summary.shadow_highlight}"
            ),
            (
                f"Planes: {summary.plane_cols}x{summary.plane_rows} cells | "
                f"HScroll={summary.hscroll_mode} VScroll={summary.vscroll_mode} | "
                f"Window active={summary.window_active} "
                f"(H=0x{summary.window_h_reg:02X}, V=0x{summary.window_v_reg:02X})"
            ),
            (
                f"Bases: NTAB=0x{summary.ntab:04X} NTWB=0x{summary.ntwb:04X} "
                f"NTBB=0x{summary.ntbb:04X} SATB=0x{summary.satb:04X} "
                f"HSCB=0x{summary.hscb:04X}"
            ),
            (
                f"HScroll distinct: A={summary.distinct_hscroll_a} "
                f"sample={list(summary.sample_hscroll_a)}, "
                f"B={summary.distinct_hscroll_b} "
                f"sample={list(summary.sample_hscroll_b)}"
            ),
            (
                f"VScroll distinct: A={summary.distinct_vscroll_a}, "
                f"B={summary.distinct_vscroll_b}"
            ),
            (
                f"VRAM tiles: nonzero={summary.nonzero_vram_tiles}/2048 | "
                f"PlaneA unique={summary.plane_a_unique_tiles} "
                f"(high_prio={summary.plane_a_high_prio_tiles}) | "
                f"PlaneB unique={summary.plane_b_unique_tiles} "
                f"(high_prio={summary.plane_b_high_prio_tiles}) | "
                f"Combined BG unique={summary.combined_bg_unique_tiles}"
            ),
            (
                f"Sprites: linked={summary.linked_sprites} "
                f"visible={summary.visible_sprites} "
                f"cells={summary.total_sprite_cells} "
                f"unique_tiles={summary.sprite_unique_tiles} "
                f"prio(hi/lo)={summary.high_prio_sprites}/{summary.low_prio_sprites} "
                f"max/line={summary.max_sprites_per_line} "
                f"max_px/line={summary.max_sprite_pixels_per_line} "
                f"palettes={list(summary.sprite_palettes_used)}"
            ),
            (
                f"CRAM: nonzero_per_line={list(summary.cram_nonzero_per_line)} "
                f"unique_nonzero={summary.cram_unique_nonzero_colors}"
            ),
            (
                f"System: zstate=0x{summary.zstate:02X} zbank=0x{summary.zbank:06X} "
                f"zram_nonzero={summary.zram_nonzero_bytes}/{SIZE_ZRAM} "
                f"wram_nonzero={summary.work_ram_nonzero_bytes}/{SIZE_WORK_RAM} "
                f"io_reg[0]=0x{summary.io_reg_0:02X}"
            ),
        ]
    )
    return "\n".join(lines)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Analyze packed GENPLUS-GX 1.7.6 savestate files."
    )
    parser.add_argument(
        "state_files",
        nargs="+",
        type=Path,
        metavar="STATE_FILE",
        help="Genesis Plus GX .state file(s) to decode",
    )
    parser.add_argument(
        "--json",
        action="store_true",
        dest="as_json",
        help="emit machine-readable JSON list",
    )
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        results = [(path, analyze_state_file(path)) for path in args.state_files]
    except (OSError, ValueError) as error:
        parser.error(str(error))

    if args.as_json:
        payload = [{"file": str(path), **asdict(summary)} for path, summary in results]
        print(json.dumps(payload, indent=2))
        return 0

    for index, (path, summary) in enumerate(results):
        if index:
            print()
        print(format_summary(summary, source=path))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
