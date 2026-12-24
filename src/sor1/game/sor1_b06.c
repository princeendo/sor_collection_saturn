/* Batch 6: the ground under an object, the camera and its planes, the panel's sums,
 * a stage's colour cycles and its opening. */
#include "sor1_game.h"

enum { VDP_DATA = 0xC00000 };

/* @routine $00AD30
 * The kind of ground at an object's place moved by `dx`, `dz` and `dy` (each result
 * at least 0): 0 when the object is above it. `*height` is the ground's height. */
uint8_t sor1_ground(uint32_t object, uint16_t dx, uint16_t dz, uint16_t dy, uint16_t *height) {
    uint16_t x = (uint16_t)(dx + sor1_r16(object + 0x10u)), z = (uint16_t)(dz + sor1_r16(object + 0x14u));
    uint16_t y = (uint16_t)(dy + sor1_r16(object + 0x18u));
    if ((x & 0x8000u) != 0u) x = 0u;
    if ((y & 0x8000u) != 0u) y = 0u;
    if ((z & 0x8000u) != 0u) z = 0u;
    const uint32_t row = (uint32_t)(z >> 3) * sor1_r16(0xFFE02Eu);
    sor1_left_d2 = (uint16_t)(row + (x >> 4));
    const uint8_t pair = sor1_r8(0xFFA000u + (uint32_t)(int16_t)sor1_left_d2);
    const uint32_t ground = (x & 8u) != 0u ? pair & 0x0Fu : pair >> 4;
    const uint8_t kind = sor1_data(sor1_r32(0xFFFC34u) + ground, 1u)[0];
    *height = sor1_be16(sor1_data(sor1_r32(0xFFFC38u) + ground * 2u, 2u));
    return y < *height ? 0u : kind;
}

/* @routine $01048C
 * Copy 16 bytes. The original leaves both addresses after them. */
void sor1_copy16(uint32_t from, uint32_t to) {
    const uint8_t *data = sor1_data(from, 16u);
    for (uint32_t i = 0; i < 16u; i += 4u) sor1_w32(to + i, sor1_be32(data + i));
}

/* @routine $0107F2
 * Put each player in the game ($FFFF18) into play: the character, and two special
 * attacks. */
void sor1_players_start(void) {
    const uint8_t playing = sor1_r8(0xFFFF18u);
    for (uint32_t i = 0; i < 2u; i++) {
        if ((playing >> i & 1u) == 0u) continue;
        const uint32_t player = 0xFFB800u + i * 0x80u;
        sor1_w8(player + 0x50u, sor1_r8(0xFFFF1Eu + i));
        sor1_w8(player, 1u);
        sor1_w8(0xFFFF21u + i * 3u, 2u);
        sor1_w8(player + 0x59u, sor1_r8(player + 0x59u) | 4u);
        sor1_w8(player + 0x4Bu, sor1_r8(player + 0x4Bu) | 8u);
    }
}

/* @routine $010CE6
 * A digit of two cells, one above the other, in a map of 40 columns. The original
 * leaves the next column's address in A1. */
void sor1_digit_cells(uint32_t to, uint16_t digit, uint16_t first) {
    const uint16_t cell = (uint16_t)(digit * 2u + first);
    sor1_w16(to, cell);
    sor1_w16(to + 0x50u, (uint16_t)(cell + 1u));
}

/* @routine $010DCA
 * Add entry `index` of the table at $010DDA to the decimal (BCD) byte before `end`. */
void sor1_decimal_add(uint32_t end, uint16_t index) {
    const uint32_t a = sor1_r8(end - 1u);
    const uint32_t b = sor1_data(0x010DDDu + (uint32_t)(int16_t)(uint16_t)(index * 4u), 1u)[0];
    uint32_t sum = a + b;
    if ((a & 0x0Fu) + (b & 0x0Fu) > 9u) sum += 6u;
    if (sum > 0x9Fu) sum += 0x60u;
    sor1_w8(end - 1u, (uint8_t)sum);
}

/* @routine $010F6A
 * A colour number is kept if it is 1, 12 or 13; any other becomes 0. */
uint8_t sor1_colour_kept(uint8_t colour) { return colour == 1u || colour == 0x0Cu || colour == 0x0Du ? colour : 0u; }

/* Eight rows of a tile, `value` but for a mask of rows of colour 2. */
static void tile_rows(uint32_t value, uint32_t twos) {
    const uint32_t two = sor1_be32(sor1_data(0x0110A8u, 4u));
    for (uint32_t i = 0; i < 8u; i++) sor1_dev_write(VDP_DATA, (twos >> i & 1u) != 0u ? two : value, 4u);
}

/* @routine $011072
 * The tile of a finished bar at `source`, which leaves the list at `slot`. */
void sor1_bar_tile(uint32_t slot, uint32_t source) {
    sor1_w32(slot, 0u);
    tile_rows(sor1_be32(sor1_data(source, 4u)), 0xC1u);
}

/* @routine $011090
 * A tile with three rows of colour 2 above five of `value`. */
void sor1_bar_tile_plain(uint32_t value) { tile_rows(value, 0x07u); }

/* @routine $01119E
 * The stage's colour cycles, from the table at $01C400, set up at $FFEE00: records
 * of an on flag, the time twice, a step, the count of steps, the address of the colours and
 * how many a step takes; the colours, each after its place in the palette, from $FFEE40. */
void sor1_cycles_start(void) {
    uint32_t record = 0xFFEE00u, colours = 0xFFEE40u, list = 0x01C400u;
    list += (uint32_t)(int16_t)sor1_be16(sor1_data(list + sor1_r16(0xFFFF02u) * 2u, 2u));
    for (uint32_t i = 0;; i += 2u) {
        const uint16_t offset = sor1_be16(sor1_data(list + i, 2u));
        if ((offset & 0x8000u) != 0u) break;
        uint32_t from = list + offset;
        const uint8_t *head = sor1_data(from, 6u);
        sor1_w16(record, 1u);
        sor1_w16(record + 2u, sor1_be16(head));
        sor1_w16(record + 4u, sor1_be16(head));
        sor1_w16(record + 6u, 0u);
        sor1_w16(record + 8u, sor1_be16(head + 2));
        sor1_w16(record + 10u, (uint16_t)colours);
        sor1_w16(record + 12u, sor1_be16(head + 4));
        record += 14u;
        from += 6u;
        uint16_t w;
        do { /* packed as in sor1_palette_words() */
            w = sor1_be16(sor1_data(from, 2u));
            from += 2u;
            sor1_w16(colours, (uint16_t)(((uint32_t)(w >> 12) | (w & 0x10u) | (w & 0x100u) >> 3) * 2u));
            sor1_w16(colours + 2u, w & 0x0EEEu);
            colours += 4u;
        } while ((w & 1u) == 0u);
    }
    sor1_w16(record, 0u);
}

/* @routine $019656
 * Where the block at X `x`, Y `y` of a plane is: its address in the block map `map`,
 * and in `*place` its cell in VRAM. The map repeats every `width` by `height`
 * pixels; `row` moves both down by rows of blocks. */
uint32_t sor1_plane_block(uint32_t plane, uint32_t map, int16_t x, int16_t y, int16_t width, int16_t height, uint16_t row,
                          uint16_t *place) {
    const uint16_t in_x = (uint16_t)(x % width), in_y = (uint16_t)(y % height);
    const uint16_t line = (uint16_t)((in_y >> 4) + row);
    const uint16_t block = (uint16_t)((in_x >> 4) + (uint32_t)line * sor1_r16(plane + 0x2Eu));
    const uint32_t down = ((uint16_t)y + (uint32_t)row * 16u) & 0xF0u;
    const uint32_t cell = (((uint16_t)x & 0x1FFu) >> 2) + (down << 4);
    *place = (uint16_t)((cell & 0x0FFCu) | ((plane & 0xFFFFu) == 0xE000u ? 0x4000u : 0x6000u));
    return map + (uint32_t)(int16_t)block;
}

/* @routine $019CC6
 * Begin a plane's strips (+$46, one more than +$44 says): each its X, at its own
 * share of the plane's, and the plane's Y. */
void sor1_strips_start(uint32_t plane) {
    const int16_t x = (int16_t)sor1_r16(plane + 2u);
    const uint16_t y = sor1_r16(plane + 0x0Eu), last_block = (uint16_t)(sor1_r16(plane + 0x2Eu) - 1u);
    const uint32_t count = sor1_r16(plane + 0x44u) + 1u;
    uint32_t strip = plane + 0x46u;
    for (uint32_t i = 0; i < count; i++, strip += 0x12u) {
        const int32_t its = (int32_t)x * (int16_t)sor1_r16(strip + 6u) / (int16_t)sor1_r16(strip + 8u);
        sor1_w16(strip + 4u, last_block);
        sor1_w16(strip + 0x0Au, (uint16_t)its);
        sor1_w16(strip + 0x0Cu, (uint16_t)its);
        sor1_w16(strip + 0x0Eu, y);
        sor1_w16(strip + 0x10u, y);
    }
}

/* @routine $011B12
 * Ask for a stage's music (at $FFF00A), and set $FFFB3E. */
void sor1_stage_music(void) {
    const uint16_t stage = sor1_r16(0xFFFF02u);
    uint8_t song = 0x87u;
    sor1_w16(0xFFFB3Eu, 3u);
    if (sor1_r8(0xFFFA43u) == 0u) {
        if ((sor1_r8(0xFFFA05u) & 0x40u) == 0u) song = sor1_data(0x011B44u + stage, 1u)[0];
        else if (stage == 7u) song = 0x90u;
    }
    sor1_w8(0xFFF00Au, song);
}

/* @routine $018F5C
 * How far the camera moves (+$A, at most 3 pixels) to keep the players' screen X
 * (+$28) between $110 and $130; with both in the game it moves only when that leaves
 * neither behind. */
void sor1_camera_follow(uint32_t plane) {
    enum { LEFT = 0x1100000, RIGHT = 0x1300000, MOST = 0x30000 };
    const uint8_t playing = sor1_r8(0xFFFF18u);
    uint32_t low, high;
    if (playing == 3u) {
        low = sor1_r32(0xFFB828u);
        high = sor1_r32(0xFFB8A8u);
        if (low > high) {
            const uint32_t swap = low;
            low = high;
            high = swap;
        }
    } else if ((playing & 3u) != 0u) {
        low = high = sor1_r32((playing & 1u) != 0u ? 0xFFB828u : 0xFFB8A8u);
    } else {
        return;
    }
    const int32_t left = (int32_t)(low - LEFT), right = (int32_t)(high - RIGHT);
    int32_t move;
    if (high >= RIGHT) {
        if (low < LEFT) return;
        move = (uint32_t)right < (uint32_t)left ? right : left; /* a player left of the screen is far right */
    } else {
        if (low >= LEFT) return;
        move = right > left ? right : left;
    }
    if (move < -MOST) move = -MOST;
    if (move > MOST) move = MOST;
    sor1_w32(plane + 0x0Au, (uint32_t)move);
}

/* @routine $019074
 * Move the camera's X (+2, the last one at +6) by +$A, from +$1E to +$1A. */
void sor1_camera_move_x(uint32_t plane) {
    const int32_t lowest = (int32_t)sor1_r32(plane + 0x1Eu), highest = (int32_t)sor1_r32(plane + 0x1Au);
    const uint32_t before = sor1_r32(plane + 2u);
    int32_t x = (int32_t)(before + sor1_r32(plane + 0x0Au));
    if (lowest >= x) x = lowest;
    else if (highest <= x) x = highest;
    sor1_w32(plane + 2u, (uint32_t)x);
    sor1_w16(plane + 2u, sor1_r16(plane + 2u) & 0x3FFFu);
    sor1_w32(plane + 6u, before & 0x3FFFFFFFu);
}

/* @routine $019282
 * Shake the camera's Y (+$E) by 3 pixels while $FFFA44 is set, for $FFFA45 frames. */
void sor1_camera_shake(uint32_t plane) {
    if (sor1_r8(0xFFFA44u) == 0u) return;
    const uint8_t left = (uint8_t)(sor1_r8(0xFFFA45u) - 1u);
    sor1_w8(0xFFFA45u, left);
    if (left == 0u) sor1_w8(0xFFFA44u, 0u);
    sor1_w16(plane + 0x0Eu, (uint16_t)(sor1_r16(plane + 0x0Eu) + ((left & 1u) != 0u ? 3u : 0xFFFDu)));
}

/* @routine $0192A4
 * With bit 0 of $FFFA1B set, keep the camera's place and limits (from +$8C) and open
 * the limits for the scene that follows. */
void sor1_camera_release(uint32_t plane) {
    if ((sor1_r8(0xFFFA1Bu) & 1u) == 0u) return;
    for (uint32_t i = 0; i < 16u; i += 4u) sor1_w32(plane + 0x96u + i, sor1_r32(plane + 0x1Au + i));
    const uint32_t x = sor1_r32(plane + 2u);
    sor1_w32(plane + 0x8Cu, x);
    sor1_w32(plane + 0x90u, sor1_r32(plane + 0x0Eu));
    sor1_w16(plane + 0x94u, sor1_r16(plane));
    if (sor1_r16(0xFFFF02u) != 6u) {
        sor1_w16(plane, (uint16_t)(sor1_r16(plane) + 4u));
        const uint32_t lowest = x - 0x3000000u;
        sor1_w32(plane + 0x1Eu, (lowest & 0x80000000u) == 0u ? lowest : 0u);
        return;
    }
    sor1_w16(plane, (uint16_t)(sor1_r16(plane) + 1u));
    sor1_w32(plane + 0x22u, 0x5000000u);
    sor1_w32(plane + 0x1Eu, 0u);
    sor1_w16(0xFFE022u, (uint16_t)(0x500u - sor1_r16(plane + 0x90u)));
    sor1_w32(0xFFE01Eu, 0u);
    sor1_w16(0xFFE000u, (uint16_t)(sor1_r16(0xFFE000u) + 4u));
    sor1_w32(0xFFE09Eu, sor1_r32(0xFFE022u));
    sor1_w32(0xFFE0A2u, sor1_r32(0xFFE026u));
    sor1_w32(0xFFE08Cu, sor1_r32(0xFFE002u));
    sor1_w32(0xFFE090u, sor1_r32(0xFFE00Eu));
}
