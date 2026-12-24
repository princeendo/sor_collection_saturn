/* Batch 50: larger fills and copies, the sprites put before the others, the panel's bars,
 * its tiles and blinking cells, the queued sends of a frame, and the time. */
#include "sor1_game.h"

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004 };

/* @routine $0103FE
 * Store `value` in nine longwords. */
void sor1_fill36(uint32_t dst, uint32_t value) {
    sor1_w32(dst, value);
    (void)sor1_fill32(dst + 4u, value);
}

/* @routine $0103F0
 * In sixteen. */
void sor1_fill64(uint32_t dst, uint32_t value) {
    for (uint32_t i = 0; i < 64u; i += 32u) (void)sor1_fill32(dst + i, value);
}

/* @routine $0103D0
 * In 32. Returns the address after them. */
uint32_t sor1_fill128(uint32_t dst, uint32_t value) {
    sor1_fill64(dst, value);
    sor1_fill64(dst + 64u, value);
    return dst + 128u;
}

/* @routine $012B02
 * Clear the 128 bytes of an object. */
void sor1_object_clear_12b02(uint32_t object) { (void)sor1_fill128(object, 0u); }

/* @routine $01045C
 * Copy 112 bytes. The original leaves both addresses after them. */
void sor1_copy112(uint32_t from, uint32_t to) {
    sor1_copy32(from, to);
    sor1_copy80(from + 32u, to + 32u);
}

/* @routine $010454
 * Copy 128 bytes. The original leaves both addresses after them. */
void sor1_copy128(uint32_t from, uint32_t to) {
    sor1_copy16(from, to);
    sor1_copy112(from + 16u, to + 16u);
}

/* @routine $010496
 * Four tiles to the VDP data port. Returns the address after them. */
uint32_t sor1_tile_send4(uint32_t tiles) { return sor1_tile_send2(sor1_tile_send2(tiles)); }

/* @routine $010B2E
 * Put `count` sprites, a list of 8 bytes each at `sprites`, before those of the table at
 * $FFDA10: $FF9800 is where the new table is made, and the old sprites' links (the byte at
 * +3, 0 in the last) go up by `links`. A longword of 0 follows the 624 bytes copied back. */
void sor1_sprites_before(uint32_t sprites, uint32_t count, uint8_t links) {
    const uint8_t *data = sor1_data(sprites, count * 8u);
    uint32_t to = 0xFF9800u;
    for (uint32_t i = 0; i < count * 8u; i += 4u, to += 4u) sor1_w32(to, sor1_be32(data + i));
    uint32_t from = 0xFFDA10u, sprite;
    for (; ((sprite = sor1_r32(from)) & 0xFFu) != 0u; from += 8u, to += 8u) {
        sor1_w32(to, (sprite & 0xFFFFFF00u) | ((sprite + links) & 0xFFu));
        sor1_w32(to + 4u, sor1_r32(from + 4u));
    }
    sor1_w32(to, sprite);
    for (uint32_t i = 0; i < 512u; i += 128u) sor1_copy128(0xFF9800u + i, 0xFFDA10u + i);
    sor1_copy112(0xFF9A00u, 0xFFDC10u);
    sor1_w32(0xFFDC80u, 0u);
}

/* @routine $010B70
 * While $FFFA4C is set, the eight sprites at $010BB8 before the others, or in stage 8 ten at
 * $010C38 (eight at $010BF8 with bit 7 of $FFFF44): fewer left in $FFFA03, more used in
 * $FFFA02. Returns `next`, where the next sprite goes, after them. */
uint32_t sor1_message_sprites(uint32_t next) {
    if (sor1_r8(0xFFFA4Cu) == 0u) return next;
    uint32_t sprites = 0x010BB8u;
    uint8_t count = 8u;
    if (sor1_r16(0xFFFF02u) == 7u) {
        const bool other = (sor1_r8(0xFFFF44u) & 0x80u) != 0u;
        sprites = other ? 0x010BF8u : 0x010C38u;
        count = other ? 8u : 10u;
    }
    sor1_sprites_before(sprites, count, count);
    sor1_w8(0xFFFA03u, (uint8_t)(sor1_r8(0xFFFA03u) - count));
    sor1_w8(0xFFFA02u, (uint8_t)(sor1_r8(0xFFFA02u) + count));
    return next + count * 8u;
}

/* @routine $010E42
 * The panel's tiles, but in a demonstration: 64 bytes for the stage out of $06F3D4, with
 * only three colours kept (sor1_colour_kept()), then letters and digits out of $01D0DA in
 * colour 1. Stage 8 sends some of them to three more places. */
void sor1_panel_tiles(void) {
    if (sor1_r8(0xFFFF2Au) != 0u) return;
    sor1_nemesis(0x06F3D4u, 0xFF8000u);
    const uint32_t stage = 0xFF8060u + sor1_r16(0xFFFF02u) * 64u;
    for (uint32_t i = 0; i < 64u; i++) {
        const uint8_t two = sor1_r8(stage + i);
        sor1_w8(stage + i, (uint8_t)(sor1_colour_kept(two >> 4) << 4 | sor1_colour_kept(two & 15u)));
    }
    sor1_dev_write(VDP_CTRL, 0x5FC00003u, 4u);
    (void)sor1_tile_send2(stage);
    sor1_nemesis(0x01D0DAu, 0xFF8000u);
    for (uint32_t i = 0; i < 0x2B8u; i++) sor1_w32(0xFF8000u + i * 4u, sor1_r32(0xFF8000u + i * 4u) & 0x11111111u);
    sor1_dev_write(VDP_CTRL, 0x52400003u, 4u);
    sor1_tile_rows_send4(0x010F5Cu, 0xFF8000u, 10u);
    if (sor1_r16(0xFFFF02u) == 7u) {
        sor1_dev_write(VDP_CTRL, 0x7E200003u, 4u);
        sor1_tile_rows_send(0x010F60u, 0xFF8000u, 0u, 0u);
        sor1_dev_write(VDP_CTRL, 0x6F000002u, 4u);
        sor1_tile_rows_send4(0x010F5Eu, 0xFF8000u, 1u);
        sor1_dev_write(VDP_CTRL, 0x5C000002u, 4u);
        sor1_tile_rows_send4(0x010F5Cu, 0xFF8000u, 10u);
    }
    sor1_dev_write(VDP_CTRL, 0x7E800003u, 4u);
    sor1_tile_rows_send4(0x010F67u, 0xFF8000u, 2u);
}

/* @routine $011564
 * The palette at $0115AC, tile set 5 and one more tile ($01158C) to VRAM $DB20. */
void sor1_panel_palette(void) {
    sor1_palette_full(0x0115ACu);
    sor1_tiles_unpack(5u);
    sor1_dev_write(VDP_CTRL, 0x5B200003u, 4u);
    (void)sor1_tile_send(0x01158Cu);
}

/* @routine $01152A
 * Send the blocks of cells queued at $FFED84 ($FFED80 counts them): the cells' address,
 * the last column, the last row and the first word of the VDP command. */
void sor1_blocks_send(void) {
    const uint32_t count = sor1_r16(0xFFED80u);
    if (count == 0u) return;
    sor1_w16(0xFFED80u, 0u);
    for (uint32_t i = 0, block = 0xFFED84u; i < count; i++, block += 10u) {
        uint32_t cells = sor1_r32(block), command = (uint32_t)sor1_r16(block + 8u) << 16 | 3u;
        const uint32_t last_column = sor1_r16(block + 4u), last_row = sor1_r16(block + 6u);
        for (uint32_t row = 0; row <= last_row; row++, command += 0x800000u) {
            sor1_dev_write(VDP_CTRL, command, 4u);
            for (uint32_t x = 0; x <= last_column; x++, cells += 2u) {
                sor1_dev_write(VDP_DATA, sor1_be16(sor1_data(cells, 2u)), 2u);
            }
        }
    }
}

/* @routine $012576
 * The text boxes' sends: with bit 0 of $FFDE0E set, blank the large box (eight rows with
 * bit 7 of $FFFF44, else four), with bit 1 the two small ones; then tile map 2 or 8 by
 * $FFDE02 (1, 2), and the maps waiting at $FFDE60 and $FFDEA0. */
void sor1_boxes_send(void) {
    const uint8_t blank = sor1_r8(0xFFDE0Eu);
    if ((blank & 1u) != 0u) sor1_cells_fill(0x52100003u, 0x18u, (sor1_r8(0xFFFF44u) & 0x80u) != 0u ? 7u : 3u, 0x86D7u);
    if ((blank & 2u) != 0u) {
        sor1_cells_fill(0x52820003u, 4u, 2u, 0x86D7u);
        sor1_cells_fill(0x52C40003u, 4u, 2u, 0x86D7u);
    }
    sor1_w8(0xFFDE0Eu, blank & 0xFCu);
    const uint16_t map = sor1_r16(0xFFDE02u);
    if (map != 0u) {
        sor1_w16(0xFFDE02u, 0u);
        if (map == 1u) sor1_tilemap_2();
        else sor1_tilemap_8();
    }
    sor1_tilemap_waiting(0xFFDE60u);
    sor1_tilemap_waiting(0xFFDEA0u);
}

/* @routine $0114DA
 * A frame's sends while a stage plays: the text boxes, tile map 4 with bit 0 of $FFFA18
 * set, the queued blocks, and the tiles at $FFFB1C, to two places. */
void sor1_stage_send(void) {
    sor1_boxes_send();
    const uint8_t flags = sor1_r8(0xFFFA18u);
    if ((flags & 1u) != 0u) {
        sor1_w8(0xFFFA18u, flags & 0xFEu);
        sor1_tilemaps(4u);
    }
    sor1_blocks_send();
    const uint16_t tiles = sor1_r16(0xFFFB1Cu);
    if (tiles == 0u) return;
    sor1_w16(0xFFFB1Cu, 0u);
    sor1_tile_rows6_send(tiles, 0x6B800003u);
    sor1_tile_rows6_send(tiles, 0x6BC00003u);
}

/* @routine $010C88
 * Every 90 calls one off the time, but while $FFFA79 or $FFFA1A is set or a player in the
 * game is not in play. */
void sor1_time_step(void) {
    if (sor1_r8(0xFFFA79u) != 0u || sor1_r8(0xFFFA1Au) != 0u) return;
    const uint16_t left = (uint16_t)(sor1_r16(0xFFFB58u) - 1u);
    sor1_w16(0xFFFB58u, left);
    if (left != 0u) return;
    sor1_w16(0xFFFB58u, 90u);
    if (sor1_players_in()) sor1_time_add(12u);
}

/* @routine $011876
 * The ten cells at `cells` of a boss's bar, by the strength (+$32) of the object `slot`
 * names, if it is of `type`, else empty: out of `table` full cells, one filled in part and empty ones;
 * the part's colour rows (from $011930) go after the name in the slot. A strength past 20 is
 * ten cells of $86FA, past 24 of $86FB. */
void sor1_boss_bar(uint32_t slot, uint32_t cells, uint32_t table, uint8_t type) {
    const uint16_t boss = sor1_r16(slot);
    uint16_t width = 0u;
    if (boss != 0u && sor1_r8(boss) == type) width = sor1_r16(boss + 0x32u);
    width = (width & 0x8000u) != 0u ? 0u : (uint16_t)(width << 2);
    if (width > 0x50u) {
        const uint32_t two = width > 0x60u ? 0x86FB86FBu : 0x86FA86FAu;
        sor1_w32(cells, two);
        sor1_fill16(cells + 4u, two);
        return;
    }
    const uint8_t *from = sor1_data(table + (10u - width / 8u) * 2u, 20u);
    for (uint32_t i = 0; i < 20u; i += 2u) sor1_w16(cells + i, sor1_be16(from + i));
    sor1_w32(slot + 2u, sor1_be32(sor1_data(0x011930u + width % 8u * 4u, 4u)));
}

/* @routine $0117FC
 * The bosses' bars ($FFF500 says they are to be sent) and the ten cells at $01197E, by the
 * number at $FFF50E: the table at $011950 has whether there are two bosses, and their type.
 * They need $FFFA77, or bit 6 of $FFFA05 outside stage 8; stage 7 then sets $FFFA73 once,
 * with $50 in $FFFA74, instead. */
void sor1_boss_bars(void) {
    const uint16_t stage = sor1_r16(0xFFFF02u);
    if (sor1_r8(0xFFFA77u) == 0u) {
        if (stage == 7u || (sor1_r8(0xFFFA05u) & 0x40u) == 0u) return;
        if (stage == 6u) {
            if (sor1_r8(0xFFFA73u) == 0u) {
                sor1_w8(0xFFFA73u, 1u);
                sor1_w8(0xFFFA74u, 0x50u);
            }
            return;
        }
    }
    const uint16_t number = sor1_r16(0xFFF50Eu);
    if (number == 0u) return;
    sor1_w8(0xFFF500u, 1u);
    const uint8_t *entry = sor1_data(0x011950u + number * 2u, 2u);
    if (entry[0] != 0u) sor1_boss_bar(0xFFF508u, 0xFFF54Eu, 0x011906u, entry[1]);
    sor1_boss_bar(0xFFF502u, 0xFFF51Au, 0x0118DCu, entry[1]);
    sor1_copy16(0x01197Eu, 0xFFF53Au);
    sor1_w32(0xFFF54Au, sor1_be32(sor1_data(0x01198Eu, 4u)));
}

/* @routine $0116DC
 * Every eight calls (the count at `count`; bit 0 of the next byte alternates) the cells
 * at `cells` in the panel, from the texts at $011754 or $011764. */
void sor1_blink_cells(uint32_t count, uint32_t cells) {
    const uint8_t left = (uint8_t)(sor1_r8(count) - 1u);
    sor1_w8(count, left);
    if (left != 0u) return;
    sor1_w8(count, 8u);
    const uint8_t odd = sor1_r8(count + 1u);
    sor1_w8(count + 1u, odd ^ 1u);
    sor1_w16(cells - 0x3Au, 0x06D7u);
    sor1_text_cells_t at = sor1_text_cells((odd & 1u) != 0u ? 0x011764u : 0x011754u, cells);
    sor1_w16(at.to, 0x06D7u);
    at = sor1_text_cells(at.text, at.to + 2u);
    for (uint32_t i = 0; i < 6u; i += 2u) sor1_w16(at.to + i, 0x06D7u);
}

/* @routine $011774
 * sor1_score_cells() for player 1. */
void sor1_score_cells_1(void) { sor1_score_cells(0xFFFFB800u); }

/* @routine $012730
 * Whether the score at `score` goes among the best: above the last of them ($FFFFB6). The
 * original compares the low word of the score, not the stage and the word at $FFFFC2 it has
 * just read, with the last's two other words when both are the same. Clears the player's marks
 * (sor1_marks_clear()). */
bool sor1_score_best(uint32_t player, uint32_t score) {
    const uint32_t mine = sor1_r32(score) & 0x3FFFFFFFu, last = sor1_r32(0xFFFFB6u) & 0x3FFFFFFFu;
    const uint16_t low = (uint16_t)mine, second = sor1_r16(0xFFFFC0u);
    sor1_marks_clear(player);
    if (mine != last) return mine > last;
    if (low != second) return low > second;
    return low > sor1_r16(0xFFFFBAu);
}

/* @routine $018A90
 * Send the line of the bonus named at $018A7E. */
void sor1_bonus_line_2(void) { (void)sor1_line_send(0x018A7Eu); }

/* @routine $018A02
 * The bonus's sends asked for in $FFFA4F: 1 is tile map 2; 2 is three lines of text, and
 * in stage 8 one more and one for each player in the game. */
void sor1_bonus_lines(void) {
    const uint8_t what = sor1_r8(0xFFFA4Fu);
    if (what == 0u) return;
    sor1_w8(0xFFFA4Fu, 0u);
    if (what == 1u) {
        sor1_tilemaps(2u);
        return;
    }
    const uint32_t list = sor1_lines_send(0x018A6Au, 2u);
    if (sor1_r16(0xFFFF02u) != 7u) return;
    (void)sor1_line_send(list);
    const uint8_t playing = sor1_r8(0xFFFF18u);
    if (playing >= 2u) sor1_bonus_line_2();
    if (playing != 2u) (void)sor1_line_send(0x018A7Au);
}
