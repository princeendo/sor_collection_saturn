/*
 * The story screens' whole lines (M2.2c): a line of the text table
 * written at once, and a row blanked. On a Japanese console both go
 * through the kanji writer ($024282, $0244C0; at the end of this file).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    IO_VERSION = 0xA10001u,     /* bit 7: an export console */
    EXPORT = 0x80u,
    TEXT_TABLE = 0xFFFF9040u,   /* long: words, each an offset from itself to a line */
    TEXT_ROW = 0xFFFF9035u,     /* byte: the row being written */
    TEXT_PLANE = 0xC000u,       /* plane A in VRAM */
    PLANE_ROW = 0x80u,
    BLANK_LINE = 0x024158u,     /* 40 spaces */
    BLANK_LINE_JP = 0x024182u,  /* 20 blank characters (1), two bytes each */
};

static bool export_console(void) { return (sor2_dev_read(IO_VERSION, 1u) & EXPORT) != 0u; }

/*
 * @routine $0240B8
 *
 * Write line `line` (D1.W) of the text table at $FF9040 whole on the
 * text row `row` (D0.W; $024016 wraps it below the first line, and
 * $FF9035 takes it): at plane A $C000 + row * $80 + 2 * its indent
 * ($02422A), through $0242A0 on an export console, else through $024282
 * ($024282). Its callers ($023BE4, $023CEE and others) return
 * at once and read no register it leaves.
 */
void sor2_story_put_line(uint16_t row, uint16_t line) {
    const uint16_t text_row = sor2_story_text_row(row);
    sor2_w8(TEXT_ROW, (uint8_t)text_row);
    uint32_t str = sor2_r32(TEXT_TABLE) + (uint32_t)(int32_t)(int16_t)(uint16_t)(line * 2u);
    str += (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(str, 2u));
    const uint16_t indent = sor2_story_text_indent(str);
    const uint16_t vram = (uint16_t)(TEXT_PLANE + 2u * indent + (uint16_t)(text_row * PLANE_ROW));
    if (export_console()) {
        sor2_story_put_string(str, vram);
    } else {
        sor2_kanji_put_string(str, vram);
    }
}

/*
 * @routine $0240FC
 *
 * Blank the text row `row` (D0.W; $024016 wraps it below the first
 * line): on an export console the 40 spaces at $024158 written from
 * plane A $C000 + row * $80 ($0242A0). A Japanese console sets $FF9035
 * to the row - 3 and goes on through $0244C0 and $024282 (outside the
 * slice). Its callers ($023E34, $023EF4) return at once and read no
 * register it leaves.
 */
void sor2_story_clear_row(uint16_t row) {
    if (export_console()) {
        const uint16_t text_row = sor2_story_text_row(row);
        sor2_story_put_string(BLANK_LINE, (uint16_t)(TEXT_PLANE + (uint16_t)(text_row * PLANE_ROW)));
        return;
    }
    const uint16_t text_row = sor2_story_text_row(row);
    sor2_w8(TEXT_ROW, (uint8_t)(text_row - 3u));
    sor2_kanji_free_row();
    sor2_kanji_put_string(BLANK_LINE_JP, (uint16_t)(TEXT_PLANE + (uint16_t)(text_row * PLANE_ROW)));
}

/* --- the Japanese text (M2.3-region) --- */

enum {
    GLYPH_SLOT = 0xFFFF8700u,  /* words, one a kanji (code - $30): its slot, negative when not loaded */
    SLOT_ROW = 0xFFFF891Cu,    /* bytes, one a slot: the text row using it, $FF free */
    SLOTS = 0x32u,
    GLYPH_DMA = 0xFFFF9018u,   /* the DMA's source registers 21-23, as written */
    GLYPH_SOURCE = 0x00FF0000u, /* the glyphs, $80 bytes each (as the 68000 addresses them) */
    TILE_ATTR = 0xFFFF9032u,   /* word: added to each tile (palette, priority) */
    SLOT_TILES = 0x00C4u,      /* the slots' first tile ($1880 in VRAM) */
};

/* The VDP command that writes VRAM at `addr`. */
static uint32_t vram_write(uint16_t addr) {
    return (uint32_t)((addr & 0x3FFFu) | 0x4000u) << 16 | (uint32_t)(addr >> 14);
}

/* $02450E: the first free slot (0 when none is), taken for the row $FF9035. */
static uint16_t slot_take(void) {
    uint16_t slot = 0u;
    while (slot < SLOTS && sor2_r8(SLOT_ROW + slot) != 0xFFu) slot++;
    if (slot == SLOTS) slot = 0u;
    sor2_w8(SLOT_ROW + slot, sor2_r8(TEXT_ROW));
    return slot;
}

/*
 * @routine $0242BE
 *
 * The kanji writer: character `c` (D0.W) as 2x2 tiles at the plane A
 * address `vram` (D1.W). A code up to $2F is a font tile, ((c - 1) * 4 + 8).
 * A higher one is a glyph of $FF0000 (code - $30) in a slot: when
 * $FF8700's word for it is negative, a free slot ($02450E) is taken for
 * the row $FF9035 and the glyph sent there by DMA ($40 words to VRAM
 * $1880 + slot * $80, with the Z80 off the bus, its source registers kept
 * at $FF9018 and the first word again by the CPU); otherwise the slot is
 * marked for the row ($0244F6). The tiles are slot * 4 + $C4. $FF9032 is
 * added to each. Interrupt masking is left out. Its callers ($024028,
 * $024282) read no register it leaves.
 */
void sor2_kanji_put(uint16_t c, uint16_t vram) {
    uint16_t tile;
    if ((int16_t)c <= 0x2F) {
        tile = (uint16_t)(((uint16_t)(c - 1u) << 2) + 8u);
    } else {
        const uint16_t glyph = (uint16_t)(c - 0x30u);
        const uint32_t at = GLYPH_SLOT + (uint32_t)(int32_t)(int16_t)(uint16_t)(glyph * 2u);
        uint16_t slot = sor2_r16(at);
        if ((int16_t)slot >= 0) {
            sor2_w8(SLOT_ROW + (uint32_t)(int32_t)(int16_t)slot, sor2_r8(TEXT_ROW)); /* $0244F6 */
        } else {
            slot = slot_take();
            sor2_w16(at, slot);
            const uint32_t src = (GLYPH_SOURCE + (uint32_t)glyph * 0x80u) >> 1;
            sor2_w32(GLYPH_DMA, 0x95009600u | (src & 0xFFu) << 16 | (src >> 8 & 0xFFu));
            sor2_w16(GLYPH_DMA + 4u, 0x977Fu);
            const uint32_t cmd = vram_write((uint16_t)((uint16_t)(slot << 2) * 0x20u + 0x1880u));
            sor2_dma_with_bus(0x94009340u, sor2_r32(GLYPH_DMA), sor2_r16(GLYPH_DMA + 4u), (uint16_t)(cmd >> 16),
                              (uint16_t)(cmd | 0x80u), cmd, sor2_r16(0xFF000000u | src << 1)); /* the first word again */
        }
        tile = (uint16_t)((uint16_t)(slot << 2) + SLOT_TILES);
    }
    tile = (uint16_t)(tile + sor2_r16(TILE_ATTR));
    for (uint16_t row = 0; row < 2u; row++) {
        sor2_vdp_ctrl32(vram_write((uint16_t)(vram + row * 0x80u)));
        sor2_vdp_data(tile++);
        sor2_vdp_data(tile++);
    }
}

/*
 * @routine $024282
 *
 * The Japanese string at `str` (A0; words, 0 ending it) from the plane A
 * address `vram` (D0.W), a character every 4 bytes ($0242BE). Its callers
 * read no register it leaves.
 */
void sor2_kanji_put_string(uint32_t str, uint16_t vram) {
    for (;; str += 2u, vram = (uint16_t)(vram + 4u)) {
        const uint16_t c = sor2_be16(sor2_data(str, 2u));
        if (c == 0u) return;
        sor2_kanji_put(c, vram);
    }
}

/*
 * @routine $0244C0
 *
 * Free the slots of the row $FF9035: each slot marked $FF, and the
 * $FF8700 word that names it set to -1. Its caller ($0240FC) reads no
 * register it leaves.
 */
void sor2_kanji_free_row(void) {
    const uint8_t row = sor2_r8(TEXT_ROW);
    for (uint16_t slot = 0; slot < SLOTS; slot++) {
        if (sor2_r8(SLOT_ROW + slot) != row) continue;
        sor2_w8(SLOT_ROW + slot, 0xFFu);
        /* shortcut: the original searches without a bound; a slot in use always has its word */
        for (uint32_t at = GLYPH_SLOT; at < 0xFFFFFFFEu; at += 2u) {
            if (sor2_r16(at) == slot) {
                sor2_w16(at, 0xFFFFu);
                break;
            }
        }
    }
}
