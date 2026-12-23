/* Batch 21: a stage's planes drawn whole and by the block, its ground, and a player set
 * back to do nothing. */
#include "sor1_game.h"

/* Draw one row of 32 blocks of a plane, from X `x` at its Y, which then goes down by a
 * block. The map repeats every `width` by `height` pixels. */
static void row_draw(uint32_t plane, uint32_t map, uint32_t queue, uint16_t x, uint16_t width, uint16_t height) {
    uint16_t place;
    const uint32_t blocks = sor1_plane_block(plane, map, (int16_t)x, (int16_t)sor1_r16(plane + 0x0Eu), (int16_t)width,
                                             (int16_t)height, 0u, &place);
    (void)sor1_row_add(queue, place, plane, blocks);
    sor1_planes_send();
    sor1_w16(plane + 0x0Eu, (uint16_t)(sor1_r16(plane + 0x0Eu) + 0x10u));
}

/* @routine $019AF4
 * Draw a whole plane of the block map `map`, a row at a time through `queue`: each of its
 * strips from its own X, or, when the plane's +$42 is 2, 16 rows from the plane's X. The
 * plane's Y (+$E) is as before at the end. */
void sor1_plane_draw(uint32_t plane, uint32_t map, uint32_t queue) {
    const uint32_t y = sor1_r32(plane + 0x0Eu);
    if (sor1_r16(plane + 0x42u) == 2u) {
        const uint16_t x = (uint16_t)(sor1_r16(plane + 2u) - 0x60u);
        for (uint32_t row = 0; row < 16u; row++) row_draw(plane, map, queue, x, 0x500u, 0x600u);
    } else {
        const uint16_t width = (uint16_t)(sor1_r16(plane + 0x2Eu) << 4);
        const uint32_t last = sor1_r16(plane + 0x44u);
        for (uint32_t i = 0; i <= last; i++) {
            const uint32_t strip = plane + 0x46u + i * 0x12u, last_row = sor1_r16(strip);
            const uint16_t x = (uint16_t)(sor1_r16(strip + 0x0Au) - 0x60u);
            for (uint32_t row = 0; row <= last_row; row++) row_draw(plane, map, queue, x, width, 0x100u);
        }
    }
    sor1_w32(plane + 0x0Eu, y);
}

/* @routine $019BD8
 * Begin a stage's ground, from the table at $019C04: where its kinds ($FFFC34) and heights
 * ($FFFC38) are, for sor1_ground(). Then what the background of stages 3, 4 and 5 needs,
 * and both planes' strips, but for stage 7. */
void sor1_ground_start(void) {
    const uint16_t stage = sor1_r16(0xFFFF02u);
    const uint32_t ground = 0x019C04u + sor1_be16(sor1_data(0x019C04u + stage * 2u, 2u));
    const uint8_t *offsets = sor1_data(ground, 4u);
    sor1_w32(0xFFFC34u, ground + sor1_be16(offsets));
    sor1_w32(0xFFFC38u, ground + sor1_be16(offsets + 2));
    switch (stage) {
    case 2u:
        sor1_sea_start();
        break;
    case 3u:
        sor1_w32(0xFFFC18u, 0x4000u);
        sor1_w32(0xFFFC1Cu, 0x20000u);
        sor1_w32(0xFFFB32u, 0x00100010u);
        for (uint32_t i = 0; i < 32u; i++) sor1_ripple_step();
        break;
    case 4u:
        sor1_w8(0xFFE0B2u, 1u);
        sor1_w16(0xFFE1B2u, 0x0101u);
        sor1_w16(0xFFFB50u, 0x20u);
        sor1_w32(0xFFE1AAu, 0xFFFFF800u);
        sor1_w16(0xFFE1A8u, 0x1428u);
        sor1_w32(0xFFE1AEu, 0u);
        break;
    case 6u:
        return;
    default:
        break;
    }
    sor1_strips_start(0xFFE000u);
    sor1_strips_start(0xFFE100u);
}

static bool block_crossed(uint16_t now, uint16_t before) { return ((now ^ before) & 0xFFF0u) != 0u; }

/* Where a block of a strip is on the map and in VRAM, by X and Y. */
static uint32_t strip_block(uint32_t plane, uint32_t map, uint32_t strip, uint16_t x, uint16_t y, uint16_t *place) {
    const uint16_t width = (uint16_t)((sor1_r16(strip + 4u) + 1u) << 4), height = (uint16_t)((sor1_r16(strip) + 1u) << 4);
    return sor1_plane_block(plane, map, (int16_t)x, (int16_t)y, (int16_t)width, (int16_t)height, sor1_r16(strip + 2u), place);
}

/* @routine $018B3C
 * Queue the blocks that a moved plane brings into view, for each strip whose X or Y (+$A
 * and +$E; +$C and +$10 before) went to another block: a column to the right or left at
 * `columns`, which a word of 0 ends, and a row below or above at `rows`. Nothing with +$B3
 * set; with +$B2 set no rows, and the columns are those from Y 0. */
void sor1_plane_edges(uint32_t plane, uint32_t map, uint32_t rows, uint32_t columns) {
    if (sor1_r8(plane + 0xB3u) != 0u) return;
    const bool whole = sor1_r8(plane + 0xB2u) != 0u;
    const uint32_t strips = plane + 0x46u, end = strips + (sor1_r16(plane + 0x44u) + 1u) * 0x12u;
    uint16_t place;
    for (uint32_t strip = strips; strip != end; strip += 0x12u) {
        const uint16_t now = sor1_r16(strip + 0x0Au), before = sor1_r16(strip + 0x0Cu);
        if (!block_crossed(now, before)) continue;
        const uint16_t x = (uint16_t)(before >= now ? now - 0x60u : before + 0x1A0u);
        const uint32_t blocks = strip_block(plane, map, strip, x, whole ? 0u : sor1_r16(strip + 0x0Eu), &place);
        columns = sor1_column_add(columns, place, plane, blocks, strip);
    }
    sor1_w16(columns, 0u);
    if (whole) return;
    for (uint32_t strip = strips; strip != end; strip += 0x12u) {
        const uint16_t now = sor1_r16(strip + 0x0Eu), before = sor1_r16(strip + 0x10u);
        if (!block_crossed(now, before)) continue;
        const uint16_t y = before >= now ? now : (uint16_t)(before + 0x100u);
        const uint32_t blocks = strip_block(plane, map, strip, (uint16_t)(sor1_r16(strip + 0x0Au) - 0x60u), y, &place);
        rows = sor1_row_add(rows, place, plane, blocks);
    }
}

/* @routine $004104
 * Clear what a player does and what it met, and set its boxes. */
void sor1_player_clear(uint32_t player) {
    sor1_w16(player + 2u, 0u);
    sor1_w8(player + 0x34u, 0u);
    sor1_w32(player + 0x40u, 0u);
    sor1_w32(player + 0x44u, 0u);
    sor1_w8(player + 0x48u, 0u);
    sor1_w8(player + 0x4Au, 0u);
    sor1_w8(player + 0x4Bu, sor1_r8(player + 0x4Bu) & 0xF3u);
    sor1_w32(player + 0x4Cu, 0u);
    sor1_w8(player + 0x58u, 0u);
    sor1_w8(player + 0x59u, sor1_r8(player + 0x59u) & 0x38u);
    sor1_w32(player + 0x5Au, 0u);
    sor1_w8(player + 0x61u, 0u);
    sor1_w16(player + 0x62u, 0u);
    sor1_w32(player + 0x7Cu, 0u);
    sor1_player_boxes(player);
}
