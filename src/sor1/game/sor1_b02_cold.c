/* Batch 2, entries off the hot path: the endings' and the story's pictures. */
#include "sor1_game.h"

SOR1_COLD_CODE

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004 };

/* @routine $03F284
 * VDP registers 11, 5, 13 and 16 for the story and ending screens. */
void sor1_vdp_story(void) {
    static const uint16_t values[4] = {0x8B03u, 0x855Cu, 0x8D2Fu, 0x9011u};
    for (uint32_t i = 0; i < 4u; i++) sor1_dev_write(VDP_CTRL, values[i], 2u);
}

/* @routine $03F65E
 * The text settings of row `row` of $03F680: $FFFA31, $FFFA33, $FFFA32, $FFFC24. */
void sor1_text_settings(uint32_t row) {
    const uint8_t *from = sor1_data(0x03F680u + row * 8u, 8u);
    sor1_w8(0xFFFA31u, from[0]);
    sor1_w8(0xFFFA33u, from[1]);
    sor1_w8(0xFFFA32u, from[2]);
    sor1_w32(0xFFFC24u, sor1_be32(from + 4));
}

/* @routine $00B736
 * The address (A6) of palette `index` of the table at $03F29C. */
uint32_t sor1_story_palette(uint32_t index) {
    return 0x03F29Cu + sor1_be16(sor1_data(0x03F29Cu + index * 2u, 2u));
}

/* @routine $00B884
 * Shown palette line `line` from the full one at $FFF480, with `level` (-15 to
 * 15) added to each component. A component stays from 0 to its full value; a
 * level below 0 starts from the shown colour alone. A set bit of `skip` leaves
 * its colour. */
void sor1_palette_level(uint32_t line, int16_t level, uint16_t skip) {
    uint32_t shown = 0xFFF400u + line * 32u;
    for (uint32_t i = 0; i < 16u; i++, shown += 2u, skip >>= 1) {
        if ((skip & 1u) != 0u) continue;
        const uint16_t from = sor1_r16(shown), full = sor1_r16(shown + 0x80u);
        uint16_t colour = 0u;
        for (uint32_t shift = 0; shift < 12u; shift += 4u) {
            int32_t part = (shift == 8u ? from >> 8 : (from >> shift) & 15) + level;
            const int32_t most = (full >> shift) & 15;
            if (part <= 0) part = 0;
            if (level >= 0 && part > most) part = most;
            colour = (uint16_t)(colour + (part << shift));
        }
        sor1_w16(shown, colour);
    }
    sor1_w8(0xFFFA01u, 1u);
}

static uint32_t vram_write(uint16_t place) {
    return (uint32_t)(0x4000u | (place & 0x3FFFu)) << 16 | place >> 14;
}

/* @routine $00B9BA
 * Tile map `index` of the table at $03F5B6 (cells, VRAM place, last column, last
 * row) to the VDP, `add` added to each cell; `row` is the step of the VRAM
 * command from row to row. */
void sor1_story_map(uint32_t index, uint16_t add, uint32_t row) {
    const uint8_t *map = sor1_data(0x03F5B6u + index * 8u, 8u);
    const uint32_t columns = map[6] + 1u, rows = map[7] + 1u;
    const uint8_t *cells = sor1_data(sor1_be32(map), columns * rows * 2u);
    uint32_t command = vram_write(sor1_be16(map + 4));
    for (uint32_t y = 0; y < rows; y++, command += row) {
        sor1_dev_write(VDP_CTRL, command, 4u);
        for (uint32_t x = 0; x < columns; x++, cells += 2) sor1_dev_write(VDP_DATA, (uint16_t)(sor1_be16(cells) + add), 2u);
    }
}

/* @routine $00BA02
 * A map of one-byte cells to VRAM `place`, 64 cells a row. */
void sor1_byte_map(uint32_t cells, uint16_t place, uint32_t last_column, uint32_t last_row) {
    const uint8_t *from = sor1_data(cells, (last_column + 1u) * (last_row + 1u));
    uint32_t command = vram_write(place);
    for (uint32_t y = 0; y <= last_row; y++, command += 0x800000u) {
        sor1_dev_write(VDP_CTRL, command, 4u);
        for (uint32_t x = 0; x <= last_column; x++) sor1_dev_write(VDP_DATA, *from++, 2u);
    }
}

/* @routine $00BA40
 * Add `delta` to plane B's line scroll ($FF5E02 up); `lines` is the last
 * line's number from the first, then the first line. */
void sor1_scroll_b_add(uint16_t delta, uint32_t lines) {
    uint32_t at = 0xFF5E02u + (lines & 0xFFFFu) * 4u;
    for (uint32_t left = (lines >> 16) + 1u; left != 0u; left--, at += 4u) sor1_w16(at, sor1_r16(at) + delta);
}

/* @routine $00BA5C
 * Set line scroll values: the high word of `value`, in plane B's if the low
 * word is not 0, else plane A's. `lines` as $00BA40's. */
void sor1_scroll_set(uint32_t value, uint32_t lines) {
    uint32_t at = ((value & 0xFFFFu) != 0u ? 0xFF5E02u : 0xFF5E00u) + (lines & 0xFFFFu) * 4u;
    for (uint32_t left = (lines >> 16) + 1u; left != 0u; left--, at += 4u) sor1_w16(at, (uint16_t)(value >> 16));
}
