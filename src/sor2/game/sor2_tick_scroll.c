/*
 * The camera's scroll up and left after the players, and the plane row or
 * column that comes into view, written to the VDP (M2.2b). Writes go
 * through sor2_vdp_* in the original's order and sizes; the original masks
 * interrupts around the drawing (MOVE SR / ORI #$0700,SR), left out.
 */
#include "sor2_game.h"

enum {
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    OBJ_LIVES = 0x82u,          /* word: negative when the player is out */
    OBJ_SHADOW_X = 0x20u,       /* word: the X the camera follows */
    OBJ_SHADOW_Y = 0x24u,       /* word: the Y the camera follows */
    STAGE = 0xFFFFFC42u,        /* word: the stage, a word offset */
    SECTION = 0xFFFFFC44u,      /* word: the section, a word offset */
    CAMERA_X = 0xFFFFFC22u,     /* word: counts down as the camera moves right */
    CAMERA_Y = 0xFFFFFC26u,     /* word: counts up as the camera moves up */
    MAP_WIDTH = 0xFFFFFC2Cu,    /* word: the map's width in blocks */
    DRAW_X = 0xFFFFFC46u,       /* word: the camera X the drawing uses */
    DRAW_Y = 0xFFFFFC48u,       /* word: the camera Y the drawing uses */
    PLANE_COMMAND = 0xFFFFFC7Cu, /* long: VDP write command of the plane's first cell */
    LAST_COLUMN = 0xFFFFFC84u,  /* word: the camera X last drawn */
    LAST_ROW = 0xFFFFFC86u,     /* word: the camera Y last drawn */
    LIMITS = 0x003996u,         /* per stage: a word offset to its section limits, 8 bytes a section */
    DRAW_LISTS = 0x003DE4u,     /* per stage: a word offset to its map header list */
    BLOCK_TABLE = 0x004092u,    /* longs: each block's cells, 32 x 32 words */
    BLOCK_ROW = 0x40u,          /* bytes between a block's rows of cells */
    PLANE_HALF = 0x00400000u,   /* the other half of a 64-cell plane row, as a command offset */
};

static inline uint32_t sx16(uint16_t v) { return (uint32_t)(int32_t)(int16_t)v; }

static uint16_t rom16(uint32_t addr) { return sor2_be16(sor2_data(addr, 2u)); }

/* A list for the stage: table + table[stage], then + the word there. */
static uint32_t stage_list(uint32_t table) {
    const uint32_t at = table + sx16(sor2_r16(STAGE));
    return at + sx16(rom16(at));
}

/* The cells of map block `n` (0-63) from the table at $004092. */
static uint32_t block_cells(uint8_t n) {
    return sor2_be32(sor2_data(BLOCK_TABLE + (uint32_t)(n & 0x3Fu) * 4u, 4u));
}

/* `count` cell words from `src`, `stride` bytes apart, to the VDP data port. */
static void write_cells(uint32_t src, uint32_t count, uint32_t stride) {
    if (count == 0u) return;
    const uint8_t *p = sor2_data(src, stride * (count - 1u) + 2u);
    for (uint32_t i = 0; i < count; i++, p += stride) sor2_vdp_data(sor2_be16(p));
}

/*
 * @routine $003BE0
 *
 * Write the plane column that comes into view at the camera's left edge:
 * with `maps` (A0) the stage's map header list and `cmd` (D5) the VDP
 * write command of the plane's first cell. The map for the section is
 * maps + the word at maps + $FC44; the block under the column, at X =
 * $150 - $FC46 and Y = $FC48 (block = >> 8, the map $FC2C blocks wide,
 * MULU), and the block below it give their cells through the long table
 * at $004092 (bits 0-5 of each map byte). With the VDP's increment at
 * $80 (a plane row), it writes the address cmd + column * 2 + row * $80
 * and 32 - row cells of the upper block ($40 bytes apart, from the cell
 * at the column and row), then, when the row is not 0, the address of the
 * column at row 0 and `row` cells of the lower block; then the increment
 * back to 2. It leaves D6.W = the command's low word (D6 = the column's
 * address before the row is added), A6 just past the lower block's last
 * cell read (its cell at the column, + $40 a cell written) and D2 = the
 * row's offset (Y & $F8) << 4 in the high word (EXT.L, SWAP) with the
 * lower block's DBRA count $FFFF in the low word, or 0 when the row is 0;
 * the stage frame's area flow and the background handler $003616 read
 * them (sor2_left_t, `in` for D3 and D7).
 */
sor2_left_t sor2_draw_column(uint32_t maps, uint32_t cmd, sor2_left_t in) {
    const uint32_t map = maps + sx16(rom16(maps + sx16(sor2_r16(SECTION))));
    const uint16_t width = sor2_r16(MAP_WIDTH);
    const uint16_t x = (uint16_t)(0x150u - sor2_r16(DRAW_X));
    const uint16_t y = sor2_r16(DRAW_Y);
    const uint16_t at = (uint16_t)((uint32_t)(y >> 8) * width + (x >> 8));
    const uint32_t block = map + sx16(at);
    const uint32_t upper = block_cells(*sor2_data(block, 1u));
    const uint32_t lower = block_cells(*sor2_data(block + sx16(width), 1u));
    const uint16_t cell_x = (uint16_t)((x & 0xF8u) >> 2);
    const uint16_t cell_y = (uint16_t)((y & 0xF8u) << 3);
    const uint32_t row = (uint32_t)(y & 0xF8u) >> 3; /* cells after the plane's bottom row */
    const uint32_t at_column = cmd + ((uint32_t)((x & 0x1F8u) >> 2) << 16);
    sor2_vdp_ctrl(0x8F80u);
    sor2_vdp_ctrl32(at_column + ((uint32_t)(y & 0xF8u) << 20));
    write_cells(upper + sx16((uint16_t)(cell_y + cell_x)), 0x20u - row, BLOCK_ROW);
    if (row != 0u) {
        sor2_vdp_ctrl32(at_column);
        write_cells(lower + sx16(cell_x), row, BLOCK_ROW);
    }
    sor2_vdp_ctrl(0x8F02u);
    in.d2 = row == 0u ? 0u : ((uint32_t)(y & 0xF8u) << 20) | 0xFFFFu;
    in.d6 = (uint16_t)at_column;
    in.a6 = lower + sx16(cell_x) + BLOCK_ROW * row;
    return in;
}

/*
 * @routine $003CCA
 *
 * Write the plane row that comes into view `below` (D4.W) pixels under the
 * camera: with `maps` (A0) and `cmd` (D5) as $003BE0, the map row for Y =
 * $FC48 + below and X = -$FC46 and three blocks side by side there (the
 * map bytes at the block and the next two). At the address cmd + column *
 * 2 + row * $80 (the VDP's increment is 2) it writes 32 - c cells of the
 * first block, from the cell column c; at the row's other plane half,
 * c + 12 cells of the second block when c is at most $14, else all 32 and,
 * back at the row's first half, c - 20 cells of the third. It leaves
 * D3.B = the third block's number * 4 (its low byte), D6.W and D7.W = the
 * command's low word (the addresses of the row's two halves), A6 just
 * past the second block's last cell read and D2 = the row's offset
 * (Y & $F8) << 4 in the high word (EXT.L, SWAP) with the last DBRA count
 * $FFFF in the low word; the stage frame's area flow reads them
 * (sor2_left_t).
 */
sor2_left_t sor2_draw_row(uint32_t maps, uint16_t below, uint32_t cmd, sor2_left_t in) {
    const uint32_t map = maps + sx16(rom16(maps + sx16(sor2_r16(SECTION))));
    const uint16_t width = sor2_r16(MAP_WIDTH);
    const uint16_t x = (uint16_t)(0u - sor2_r16(DRAW_X));
    const uint16_t y = (uint16_t)(sor2_r16(DRAW_Y) + below);
    const uint16_t at = (uint16_t)((uint32_t)(y >> 8) * width + (x >> 8));
    const uint8_t *blocks = sor2_data(map + sx16(at), 3u);
    const uint16_t cell_y = (uint16_t)((y & 0xF8u) << 3);
    const uint32_t first = block_cells(blocks[0]) + sx16((uint16_t)(((x & 0xF8u) >> 2) + cell_y));
    const uint32_t second = block_cells(blocks[1]) + sx16(cell_y);
    const uint32_t third = block_cells(blocks[2]) + sx16(cell_y);
    const uint32_t column = (uint32_t)((x & 0x1F8u) >> 2) << 16;
    const uint32_t row_at = (uint32_t)(y & 0xF8u) << 20;
    const uint32_t this_half = column & PLANE_HALF;
    const uint32_t other_half = (this_half + PLANE_HALF) & PLANE_HALF;
    const uint32_t c = (uint32_t)(x & 0xF8u) >> 3;
    sor2_vdp_ctrl32(cmd + column + row_at);
    write_cells(first, 0x20u - c, 2u);
    sor2_vdp_ctrl32(cmd + other_half + row_at);
    in.d3 = (uint8_t)((blocks[2] & 0x3Fu) << 2);
    in.d2 = ((uint32_t)(y & 0xF8u) << 20) | 0xFFFFu;
    in.d6 = (uint16_t)cmd;
    in.d7 = (uint16_t)cmd;
    if (c <= 0x14u) {
        write_cells(second, c + 12u, 2u);
        in.a6 = second + 2u * (c + 12u);
        return in;
    }
    write_cells(second, 0x20u, 2u);
    sor2_vdp_ctrl32(cmd + this_half + row_at);
    write_cells(third, c - 20u, 2u);
    in.a6 = second + 2u * 0x20u;
    return in;
}

/* Is a player who is in play (+$82 not negative) less than $80 past
 * `edge` at `field`? Then the camera stays. */
static bool holds_camera(uint32_t player, uint32_t field, uint16_t edge) {
    if ((int16_t)sor2_r16(player + OBJ_LIVES) < 0) return false;
    return (int16_t)(uint16_t)(sor2_r16(player + field) - edge) < 0x80;
}

/*
 * @routine $00385C
 *
 * Scroll the camera after the players, one pixel at most each way, when
 * a player is in play (+$82 not negative), and draw what comes into view.
 * The section's limits are the 8 bytes at row $FC44 * 4 of the list at
 * $003996 for the stage $FC42: +0 the left X limit, +2 a base for the Y
 * test, +4 the Y limit, the low byte of +6 1 when the camera scrolls up.
 *  - Up: when it does, +2 is not 0, +2 - 2 * Y is at least X (signed),
 *    Y ($FC26) is not the limit, and every player in play is at least $80
 *    below Y at +$24: Y + 1; when that is not the last row drawn ($FC86),
 *    it becomes it, $FC48/$FC46 = Y/X and $003CCA draws a row $F0 pixels
 *    down with the command at $FC7C and the stage's map list at $003DE4.
 *  - Left: when X ($FC22) is above the left limit (signed) and every
 *    player in play is at least $80 beyond -X at +$20: X - 1; when that is
 *    not the last column drawn ($FC84), it becomes it, $FC46/$FC48 = X/Y
 *    and $003BE0 draws a column.
 * It returns the D3.B, D6.W, D7.W, A6 and D2 that its drawing leaves
 * ($003CCA, $003BE0; `in` when it draws nothing), which the stage frame's
 * area flow reads; past the first test D2.W is $FC44 << 2 (the limits'
 * row) until $003BE0 sets all of D2. The background ($003162, the
 * handler $003616) reads D2.W. With both players out it returns at once
 * and D2 is what came before (the item pass's handlers: SOR2_LOOSE_D2
 * stays set); otherwise it clears SOR2_LOOSE_D2.
 */
sor2_left_t sor2_scroll_camera(sor2_left_t in) {
    if ((int16_t)sor2_r16(PLAYER1 + OBJ_LIVES) < 0 && (int16_t)sor2_r16(PLAYER2 + OBJ_LIVES) < 0) return in;
    uint32_t limits = stage_list(LIMITS) + sx16((uint16_t)(sor2_r16(SECTION) << 2));
    if ((uint8_t)rom16(limits + 6u) == 1u) {
        const uint16_t base = rom16(limits + 2u);
        const uint16_t y = sor2_r16(CAMERA_Y);
        if (base != 0u && (int16_t)(uint16_t)(base - (uint16_t)(y * 2u)) >= (int16_t)sor2_r16(CAMERA_X) &&
            rom16(limits + 4u) != y && !holds_camera(PLAYER1, OBJ_SHADOW_Y, y) &&
            !holds_camera(PLAYER2, OBJ_SHADOW_Y, y)) {
            sor2_w16(CAMERA_Y, (uint16_t)(y + 1u));
            const uint16_t new_y = sor2_r16(CAMERA_Y);
            if (new_y != sor2_r16(LAST_ROW)) {
                sor2_w16(LAST_ROW, new_y);
                sor2_w16(DRAW_Y, new_y);
                sor2_w16(DRAW_X, sor2_r16(CAMERA_X));
                in = sor2_draw_row(stage_list(DRAW_LISTS), 0xF0u, sor2_r32(PLANE_COMMAND), in);
            }
        }
    }
    limits = stage_list(LIMITS) + sx16((uint16_t)(sor2_r16(SECTION) << 2));
    in.d2 = (in.d2 & 0xFFFF0000u) | (uint16_t)(sor2_r16(SECTION) << 2);
    in.loose &= (uint8_t)~SOR2_LOOSE_D2;
    const uint16_t x = sor2_r16(CAMERA_X);
    if ((int16_t)x <= (int16_t)rom16(limits)) return in;
    const uint16_t edge = (uint16_t)(0u - x);
    if (holds_camera(PLAYER1, OBJ_SHADOW_X, edge) || holds_camera(PLAYER2, OBJ_SHADOW_X, edge)) return in;
    sor2_w16(CAMERA_X, (uint16_t)(x - 1u));
    const uint16_t new_x = sor2_r16(CAMERA_X);
    if (new_x == sor2_r16(LAST_COLUMN)) return in;
    sor2_w16(LAST_COLUMN, new_x);
    sor2_w16(DRAW_X, new_x);
    sor2_w16(DRAW_Y, sor2_r16(CAMERA_Y));
    return sor2_draw_column(stage_list(DRAW_LISTS), sor2_r32(PLANE_COMMAND), in);
}
