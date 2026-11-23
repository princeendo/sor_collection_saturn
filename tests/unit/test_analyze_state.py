"""Synthetic fixture tests for the Genesis savestate analyzer."""

from __future__ import annotations

import json
import struct
from pathlib import Path

import pytest

from tools.genesis.analyze_state import (
    MIN_STATE_SIZE,
    OFFSET_CRAM,
    OFFSET_IO_REG,
    OFFSET_REG,
    OFFSET_SAT,
    OFFSET_VRAM,
    OFFSET_VSRAM,
    OFFSET_WORK_RAM,
    OFFSET_ZBANK,
    OFFSET_ZRAM,
    OFFSET_ZSTATE,
    analyze_state_bytes,
    main,
)


def build_synthetic_state(
    *,
    header: bytes = b"GENPLUS-GX 1.7.6",
    regs: dict[int, int] | None = None,
    zstate: int = 0,
    zbank: int = 0,
    io_reg_0: int = 0,
    extra_bytes: int = 0,
) -> bytearray:
    """Create a synthetic GENPLUS-GX state buffer with zeroed memory."""
    buf = bytearray(MIN_STATE_SIZE + extra_bytes)
    assert len(header) <= 16
    buf[0 : len(header)] = header
    buf[OFFSET_ZSTATE] = zstate & 0xFF
    struct.pack_into("<I", buf, OFFSET_ZBANK, zbank)
    buf[OFFSET_IO_REG] = io_reg_0 & 0xFF
    if regs:
        for reg_idx, value in regs.items():
            buf[OFFSET_REG + reg_idx] = value & 0xFF
    return buf


def write_vram_word(buf: bytearray, vram_offset: int, value: int) -> None:
    struct.pack_into("<H", buf, OFFSET_VRAM + (vram_offset & 0xFFFE), value & 0xFFFF)


def write_sprite(
    buf: bytearray,
    *,
    satb: int,
    index: int,
    x_screen: int,
    y_screen: int,
    w_cells: int,
    h_cells: int,
    link: int,
    tile: int = 0,
    palette: int = 0,
    priority: bool = False,
) -> None:
    w0 = (y_screen + 128) & 0x1FF
    size = ((w_cells - 1) << 2) | (h_cells - 1)
    w1 = ((size & 0x0F) << 8) | (link & 0x7F)
    struct.pack_into("<HH", buf, OFFSET_SAT + index * 8, w0, w1)

    attr = (0x8000 if priority else 0) | ((palette & 3) << 13) | (tile & 0x07FF)
    xpos = (x_screen + 128) & 0x1FF
    write_vram_word(buf, satb + index * 8 + 4, attr)
    write_vram_word(buf, satb + index * 8 + 6, xpos)


def test_register_decoding_h40_and_h32() -> None:
    h40_state = build_synthetic_state(
        regs={
            0: 0x10,
            1: 0x78,
            2: 0x38,
            3: 0x3C,
            4: 0x07,
            5: 0x7F,
            10: 0x07,
            11: 0x07,
            12: 0x0F,
            13: 0x3F,
            16: 0x13,
            17: 0x84,
            18: 0x00,
        }
    )
    summary_h40 = analyze_state_bytes(h40_state)

    assert summary_h40.version == "GENPLUS-GX 1.7.6"
    assert summary_h40.display_enabled is True
    assert summary_h40.vint_enabled is True
    assert summary_h40.hint_enabled is True
    assert summary_h40.hint_counter == 0x07
    assert summary_h40.dma_enabled is True
    assert summary_h40.h40 is True
    assert summary_h40.width == 320
    assert summary_h40.height == 240
    assert summary_h40.interlace_mode == 3
    assert summary_h40.shadow_highlight is True
    assert summary_h40.hscroll_mode == "line"
    assert summary_h40.vscroll_mode == "2cell"
    assert summary_h40.plane_cols == 128
    assert summary_h40.plane_rows == 64
    assert summary_h40.ntab == 0xE000
    assert summary_h40.ntwb == 0xF000
    assert summary_h40.ntbb == 0xE000
    assert summary_h40.satb == 0xFC00
    assert summary_h40.hscb == 0xFC00
    assert summary_h40.window_h_reg == 0x84
    assert summary_h40.window_v_reg == 0x00
    assert summary_h40.window_active is True

    h32_state = build_synthetic_state(
        regs={
            1: 0x40,
            2: 0x30,
            3: 0x3F,
            4: 0x06,
            5: 0x7F,
            11: 0x02,
            12: 0x00,
            13: 0x3E,
            16: 0x22,
            17: 0x80,
            18: 0x00,
        }
    )
    summary_h32 = analyze_state_bytes(h32_state)

    assert summary_h32.h40 is False
    assert summary_h32.width == 256
    assert summary_h32.height == 224
    assert summary_h32.hscroll_mode == "cell"
    assert summary_h32.vscroll_mode == "full"
    assert summary_h32.plane_cols == 32
    assert summary_h32.plane_rows == 32
    assert summary_h32.ntab == 0xC000
    assert summary_h32.ntwb == 0xF800
    assert summary_h32.ntbb == 0xC000
    assert summary_h32.satb == 0xFE00
    assert summary_h32.hscb == 0xF800
    assert summary_h32.window_active is False


def test_hscroll_modes_and_line_scroll_detection() -> None:
    hscb = 0xEC00
    base_regs = {1: 0x40, 12: 0x01, 13: hscb >> 10}

    line_state = build_synthetic_state(regs={**base_regs, 11: 0x03})
    for line in range(224):
        band = line // 20
        write_vram_word(line_state, hscb + line * 4, 0x8000 | (band * 5))
        write_vram_word(line_state, hscb + line * 4 + 2, 0x4000 | (band + 100))

    line_summary = analyze_state_bytes(line_state)
    assert line_summary.hscroll_mode == "line"
    assert line_summary.distinct_hscroll_a == 12
    assert line_summary.distinct_hscroll_b == 12
    assert line_summary.sample_hscroll_a == (0, 5, 10, 15, 20, 25, 30, 35)
    assert line_summary.sample_hscroll_b == (100, 101, 102, 103, 104, 105, 106, 107)

    full_state = bytearray(line_state)
    full_state[OFFSET_REG + 11] = 0x00
    full_summary = analyze_state_bytes(full_state)
    assert full_summary.hscroll_mode == "full"
    assert full_summary.distinct_hscroll_a == 1
    assert full_summary.distinct_hscroll_b == 1
    assert full_summary.sample_hscroll_a == (0,)
    assert full_summary.sample_hscroll_b == (100,)

    invalid_8line_state = build_synthetic_state(regs={**base_regs, 11: 0x01})
    for line in range(16):
        write_vram_word(invalid_8line_state, hscb + line * 4, line + 1)
    invalid_8line_summary = analyze_state_bytes(invalid_8line_state)
    assert invalid_8line_summary.hscroll_mode == "invalid_8line"
    assert invalid_8line_summary.distinct_hscroll_a == 8
    assert invalid_8line_summary.sample_hscroll_a == (1, 2, 3, 4, 5, 6, 7, 8)

    cell_state = bytearray(line_state)
    cell_state[OFFSET_REG + 11] = 0x02
    for cell in range(28):
        write_vram_word(cell_state, hscb + (cell * 8) * 4, cell * 2)
    cell_summary = analyze_state_bytes(cell_state)
    assert cell_summary.hscroll_mode == "cell"
    assert cell_summary.distinct_hscroll_a == 28


def test_vsram_distinct_values() -> None:
    state = build_synthetic_state(regs={1: 0x40, 11: 0x04})
    for col in range(20):
        # Set bit 11 (0x0800) on half the Plane A words to verify 11-bit masking.
        a_val = (col % 3) | (0x0800 if col >= 10 else 0)
        b_val = col % 5
        struct.pack_into("<H", state, OFFSET_VSRAM + (col * 2) * 2, a_val)
        struct.pack_into("<H", state, OFFSET_VSRAM + (col * 2 + 1) * 2, b_val)

    # Words 40..63 are outside the 40 active VSRAM entries and must be ignored.
    for extra in range(40, 64):
        struct.pack_into("<H", state, OFFSET_VSRAM + extra * 2, 0x0333 + extra)

    summary = analyze_state_bytes(state)
    assert summary.distinct_vscroll_a == 3
    assert summary.distinct_vscroll_b == 5


def test_vram_tiles_and_nametable_wrapping() -> None:
    # Plane size 128 x 64 = 8192 entries = 16384 bytes; ntab=0xE000 wraps into 0x0000.
    state = build_synthetic_state(
        regs={
            1: 0x40,
            2: 0x38,  # ntab = 0xE000
            4: 0x05,  # ntbb = 0xA000
            16: 0x13,  # 128 cols x 64 rows
        }
    )
    # Mark three 32-byte VRAM pattern tiles non-zero in 0x2000..0x9FFF
    # (disjoint from ntab 0xE000..0x1FFF and ntbb 0xA000..0xDFFF).
    state[OFFSET_VRAM + 300 * 32] = 0x11
    state[OFFSET_VRAM + 400 * 32 + 15] = 0x22
    state[OFFSET_VRAM + 500 * 32 + 31] = 0x33

    # Plane A starts at 0xE000; entry 4096 wraps to byte 0x0000 in VRAM.
    write_vram_word(state, 0xE000, 0x8005)  # tile 5, high prio
    write_vram_word(state, 0xE002, 0x0007)  # tile 7, low prio
    write_vram_word(state, 0x0000, 0x800B)  # wrapped entry: tile 11, high prio

    # Plane B starts at 0xA000; shares tile 7 and adds tile 9.
    write_vram_word(state, 0xA000, 0x0007)
    write_vram_word(state, 0xA002, 0x8009)

    summary = analyze_state_bytes(state)
    # Non-zero 32-byte blocks: tiles 0 (wrapped 0x0000), 300, 400, 500,
    # 1280 (ntbb 0xA000), and 1792 (ntab 0xE000).
    assert summary.nonzero_vram_tiles == 6
    assert summary.plane_a_unique_tiles == 4  # tiles 0, 5, 7, 11
    assert summary.plane_b_unique_tiles == 3  # tiles 0, 7, 9
    assert summary.plane_a_high_prio_tiles == 2
    assert summary.plane_b_high_prio_tiles == 1
    assert summary.combined_bg_unique_tiles == 5  # tiles 0, 5, 7, 9, 11


def test_sat_linked_list_visibility_and_scanline_limits() -> None:
    satb = 0xF800
    state = build_synthetic_state(regs={1: 0x40, 5: satb >> 9, 12: 0x01})

    # Chain: 0 -> 3 -> 1 -> 5 -> 4 -> 0. Sprite 2 is unlinked and must be ignored.
    # Sprite 0: visible 2x2 at (10, 20), high prio, palette 1, tiles 0x7FE..0x001
    write_sprite(
        state,
        satb=satb,
        index=0,
        x_screen=10,
        y_screen=20,
        w_cells=2,
        h_cells=2,
        link=3,
        tile=0x7FE,
        palette=1,
        priority=True,
    )
    # Sprite 3: visible partially clipped 2x1 at (-8, 24), low prio, palette 3, tile 10
    write_sprite(
        state,
        satb=satb,
        index=3,
        x_screen=-8,
        y_screen=24,
        w_cells=2,
        h_cells=1,
        link=1,
        tile=10,
        palette=3,
        priority=False,
    )
    # Sprite 1: off-screen X (-8 with 1x1=8px -> ends at x=0), overlaps y=24..31
    write_sprite(
        state,
        satb=satb,
        index=1,
        x_screen=-8,
        y_screen=24,
        w_cells=1,
        h_cells=1,
        link=5,
        tile=10,
        palette=1,
        priority=False,
    )
    # Sprite 5: off-screen Y (y=-16 with 4x2=32x16 -> ends at y=0), low prio
    write_sprite(
        state,
        satb=satb,
        index=5,
        x_screen=50,
        y_screen=-16,
        w_cells=4,
        h_cells=2,
        link=4,
        tile=20,
        palette=3,
        priority=False,
    )
    # Sprite 4: visible 4x1 at (319, 223), high prio, link=0 terminates
    write_sprite(
        state,
        satb=satb,
        index=4,
        x_screen=319,
        y_screen=223,
        w_cells=4,
        h_cells=1,
        link=0,
        tile=30,
        palette=0,
        priority=True,
    )
    # Unlinked sprite 2: must not appear in counts
    write_sprite(
        state,
        satb=satb,
        index=2,
        x_screen=100,
        y_screen=100,
        w_cells=4,
        h_cells=4,
        link=0,
        tile=500,
        palette=2,
        priority=True,
    )

    summary = analyze_state_bytes(state)
    assert summary.linked_sprites == 5
    assert summary.visible_sprites == 3  # sprites 0, 3, 4
    # Cells: 4 + 2 + 1 + 8 + 4 = 19
    assert summary.total_sprite_cells == 19
    # Unique tiles: {0x7FE, 0x7FF, 0, 1} + {10, 11} + {20..27} + {30..33} = 18
    assert summary.sprite_unique_tiles == 18
    assert summary.high_prio_sprites == 2
    assert summary.low_prio_sprites == 3
    # Lines 24..31 have sprites 0 (16px), 3 (16px), 1 (8px) = 3 sprites, 40 px
    assert summary.max_sprites_per_line == 3
    assert summary.max_sprite_pixels_per_line == 40
    assert summary.sprite_palettes_used == (0, 1, 3)


def test_sat_cycle_protection_and_max_sprite_bounds() -> None:
    satb = 0xFC00
    cyclic_state = build_synthetic_state(regs={1: 0x40, 5: satb >> 9, 12: 0x01})
    write_sprite(
        cyclic_state,
        satb=satb,
        index=0,
        x_screen=0,
        y_screen=0,
        w_cells=1,
        h_cells=1,
        link=1,
    )
    write_sprite(
        cyclic_state,
        satb=satb,
        index=1,
        x_screen=8,
        y_screen=0,
        w_cells=1,
        h_cells=1,
        link=2,
    )
    write_sprite(
        cyclic_state,
        satb=satb,
        index=2,
        x_screen=16,
        y_screen=0,
        w_cells=1,
        h_cells=1,
        link=1,
    )
    cyclic_summary = analyze_state_bytes(cyclic_state)
    assert cyclic_summary.linked_sprites == 3

    # Link 64 is out-of-bounds in H32 (max 64) but valid in H40 (max 80).
    bound_state = build_synthetic_state(regs={1: 0x40, 5: satb >> 9, 12: 0x00})
    write_sprite(
        bound_state,
        satb=satb,
        index=0,
        x_screen=0,
        y_screen=0,
        w_cells=1,
        h_cells=1,
        link=64,
    )
    write_sprite(
        bound_state,
        satb=satb,
        index=64,
        x_screen=16,
        y_screen=0,
        w_cells=1,
        h_cells=1,
        link=80,
    )
    assert analyze_state_bytes(bound_state).linked_sprites == 1
    bound_state[OFFSET_REG + 12] = 0x01
    assert analyze_state_bytes(bound_state).linked_sprites == 2


def test_cram_palette_counts_and_system_fields() -> None:
    state = build_synthetic_state(zstate=0x03, zbank=0x012345, io_reg_0=0xA0)
    # Line 0: two unique colors (0x001, 0x1FF) plus unused high bits (0xFE00 -> 0)
    struct.pack_into("<HHH", state, OFFSET_CRAM, 0x001, 0x1FF, 0xFE00)
    # Line 1: repeats 0x001 and adds 0x010
    struct.pack_into("<HH", state, OFFSET_CRAM + 16 * 2, 0x001, 0x010)
    # Line 2: empty
    # Line 3: adds 0x100, 0x111, 0x1FF
    struct.pack_into("<HHH", state, OFFSET_CRAM + 48 * 2, 0x100, 0x111, 0x1FF)

    state[OFFSET_ZRAM : OFFSET_ZRAM + 5] = b"\x01\x02\x00\x04\x05"
    state[OFFSET_WORK_RAM : OFFSET_WORK_RAM + 3] = b"\xaa\xbb\xcc"

    summary = analyze_state_bytes(state)
    assert summary.cram_nonzero_per_line == (2, 2, 0, 3)
    assert summary.cram_unique_nonzero_colors == 5
    assert summary.zstate == 0x03
    assert summary.zbank == 0x012345
    assert summary.zram_nonzero_bytes == 4
    assert summary.work_ram_nonzero_bytes == 3
    assert summary.io_reg_0 == 0xA0


def test_cli_json_and_text_output(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    state_a = tmp_path / "a.state"
    state_b = tmp_path / "b.state"
    state_a.write_bytes(build_synthetic_state(regs={1: 0x40, 12: 0x01}))
    state_b.write_bytes(build_synthetic_state(regs={1: 0x40, 12: 0x00}))

    assert main(["--json", str(state_a), str(state_b)]) == 0
    payload = json.loads(capsys.readouterr().out)
    assert len(payload) == 2
    assert payload[0]["file"] == str(state_a)
    assert payload[0]["width"] == 320
    assert payload[0]["cram_nonzero_per_line"] == [0, 0, 0, 0]
    assert payload[1]["file"] == str(state_b)
    assert payload[1]["width"] == 256

    assert main([str(state_a)]) == 0
    text_out = capsys.readouterr().out
    assert f"File: {state_a}" in text_out
    assert "Display: 320x224 (H40)" in text_out
    assert "State version: GENPLUS-GX 1.7.6" in text_out


def test_error_handling_bad_headers_truncated_and_missing(tmp_path: Path) -> None:
    min_ok = build_synthetic_state(header=b"GENPLUS-GX 1.7.5")
    assert analyze_state_bytes(min_ok).version == "GENPLUS-GX 1.7.5"

    bad_prefix = build_synthetic_state(header=b"BAD-HEADER 1.7.6")
    with pytest.raises(ValueError):
        analyze_state_bytes(bad_prefix)

    old_version = build_synthetic_state(header=b"GENPLUS-GX 1.7.4")
    with pytest.raises(ValueError):
        analyze_state_bytes(old_version)

    bad_version = build_synthetic_state(header=b"GENPLUS-GX x.y.z")
    with pytest.raises(ValueError):
        analyze_state_bytes(bad_version)

    truncated = bytes(build_synthetic_state())[:-1]
    with pytest.raises(ValueError):
        analyze_state_bytes(truncated)

    trunc_file = tmp_path / "short.state"
    trunc_file.write_bytes(b"GENPLUS-GX 1.7.6")
    with pytest.raises(SystemExit) as trunc_err:
        main([str(trunc_file)])
    assert trunc_err.value.code == 2

    with pytest.raises(SystemExit) as missing_err:
        main([str(tmp_path / "missing.state")])
    assert missing_err.value.code == 2
