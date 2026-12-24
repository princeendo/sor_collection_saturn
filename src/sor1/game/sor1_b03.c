/* Batch 3: the draw list's order, sprite clipping, animation and movement, fades. */
#include <string.h>

#include "sor1_game.h"

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004 };

/* @routine $010412
 * `value` 32 times to the VDP data port: four tiles or 64 cells. */
void sor1_vdp_fill(uint32_t value) {
    uint8_t cells[128];
    for (uint32_t i = 0; i < 4u; i++, value <<= 8) cells[i] = (uint8_t)(value >> 24);
    for (uint32_t i = 4u; i < sizeof cells; i += 4u) memcpy(cells + i, cells, 4u);
    sor1_dev_tiles(cells, sizeof cells);
}

/* @routine $00AEEE
 * Sort one depth's draw list (a byte count, then objects), the nearest (highest +$14) first.
 * Of two at one depth, one with bit 7 of +1 set goes after one without. */
void sor1_draw_list_sort(uint32_t list) {
    const uint32_t end = list + 2u + sor1_r16(list);
    for (uint32_t at = list + 2u; at + 2u < end; at += 2u) {
        uint32_t first = 0xFF0000u | sor1_r16(at);
        uint16_t depth = sor1_r16(first + 0x14u);
        for (uint32_t with = at + 2u; with < end; with += 2u) {
            const uint32_t other = 0xFF0000u | sor1_r16(with);
            const uint16_t its = sor1_r16(other + 0x14u);
            if (its < depth) continue;
            if (its == depth && ((sor1_r8(first + 1u) & 0x80u) == 0u || (sor1_r8(other + 1u) & 0x80u) != 0u)) continue;
            sor1_w16(at, (uint16_t)other);
            sor1_w16(with, (uint16_t)first);
            first = other;
            depth = its;
        }
    }
}

/* @routine $00B0E8
 * Whether a sprite's Y is off the screen. The original then skips the piece's
 * other 4 bytes (A1), and sets D5 and clears Z. */
bool sor1_piece_off_y(uint16_t y) { return y < 0x60u || y >= 0x180u; }

/* @routine $00B0FE
 * Whether a sprite's X is off the screen; if so its link number is given back
 * ($FFFA02). The original also takes the 6 bytes written back (A2). */
bool sor1_piece_off_x(uint16_t x) {
    if (x >= 0x60u && x < 0x1E0u) return false;
    sor1_w8(0xFFFA02u, sor1_r8(0xFFFA02u) - 1u);
    return true;
}

/* @routine $00B118
 * A player's frame (types 1 and 7) names its two sets of cells (+$52, +$53)
 * next. Returns the address after them (A1). */
uint32_t sor1_frame_cells(uint32_t object, uint32_t frame) {
    const uint8_t type = sor1_r8(object);
    if (type != 1u && type != 7u) return frame;
    const uint8_t *cells = sor1_data(frame, 2u);
    sor1_w8(object + 0x52u, cells[0]);
    sor1_w8(object + 0x53u, cells[1]);
    return frame + 2u;
}

/* @routine $00B1A2
 * Start animation `offset` (an offset in the table `animations`) from its
 * first frame: its frame time (+$C, +$D), and the first frame's two bytes at +2. */
void sor1_animation_start(uint32_t object, uint32_t animations, uint16_t offset) {
    sor1_w16(object + 8u, offset);
    sor1_w8(object + 0xAu, 0u);
    const uint32_t at = animations + (uint32_t)(int16_t)sor1_be16(sor1_data(animations + (uint32_t)(int16_t)offset, 2u));
    const uint8_t *head = sor1_data(at, 4u);
    sor1_w8(object + 0xCu, head[1]);
    sor1_w8(object + 0xDu, head[1]);
    const uint16_t first = sor1_be16(head + 2);
    const uint32_t frame = at + 1u + (first & 0x7FFFu) + ((first & 0x8000u) != 0u ? 2u : 0u);
    const uint8_t *box = sor1_data(frame, 2u);
    sor1_w8(object + 2u, box[0]);
    sor1_w8(object + 3u, box[1]);
}

/* @routine $001844
 * $01A0D6's twin, for the objects of the select screens. */
void sor1_select_cells(uint32_t object, uint32_t body, uint32_t part) { sor1_player_cells(object, body, part); }

/* @routine $0105CE
 * One step of the fade from black: one step more of one component of the first
 * `last` + 1 shown colours, up to the full ones at $FFF480, and $FFFB0C counted
 * down. The callers test the count, which is returned. */
uint16_t sor1_fade_in(uint32_t last) {
    const uint16_t count = sor1_r16(0xFFFB0Cu);
    if ((count & 3u) != 3u) { /* a step of $FFFF: no component */
        const uint8_t *part = sor1_data(0x0105B8u + (count & 3u) * 6u, 6u);
        const uint16_t step = sor1_be16(part), mask = sor1_be16(part + 2), rest = sor1_be16(part + 4);
        for (uint32_t i = 0, at = 0xFFF400u; i <= last; i++, at += 2u) {
            const uint16_t colour = sor1_r16(at);
            const uint16_t more = (uint16_t)((colour & mask) + step);
            if ((sor1_r16(at + 0x80u) & mask) >= more) sor1_w16(at, more | (colour & rest));
        }
        sor1_w8(0xFFFA01u, 1u);
    }
    sor1_w16(0xFFFB0Cu, count - 1u);
    return (uint16_t)(count - 1u);
}

/* @routine $003A14
 * The time (+$D) of the current frame (+$A) from the list for the animation's
 * kind (+$C) in the table at $003A30. */
void sor1_frame_time(uint32_t object) {
    const uint32_t lists = 0x003A30u;
    const uint32_t list = lists + (uint32_t)(int16_t)sor1_be16(sor1_data(lists + sor1_r8(object + 0xCu) * 2u, 2u));
    sor1_w8(object + 0xDu, sor1_data(list + sor1_r8(object + 0xAu), 1u)[0]);
}

/* @routine $0080E4
 * A map of one-byte cells, `add` added to each, from the VDP command `command`,
 * 64 cells a row. */
void sor1_byte_map_add(uint32_t cells, uint32_t command, uint32_t last_column, uint32_t last_row, uint16_t add) {
    const uint8_t *from = sor1_data(cells, (last_column + 1u) * (last_row + 1u));
    for (uint32_t y = 0; y <= last_row; y++, command += 0x800000u) {
        sor1_dev_write(VDP_CTRL, command, 4u);
        for (uint32_t x = 0; x <= last_column; x++) sor1_dev_write(VDP_DATA, (uint16_t)(*from++ + add), 2u);
    }
}

/* @routine $00389A
 * Gravity: $0.E8 more downward speed (+$24). */
void sor1_gravity(uint32_t object) { sor1_w32(object + 0x24u, sor1_r32(object + 0x24u) + 0xE800u); }

/* @routine $00B21E
 * Move an object's height (+$18) by its vertical speed (+$24). */
void sor1_move_height(uint32_t object) { sor1_w32(object + 0x18u, sor1_r32(object + 0x18u) + sor1_r32(object + 0x24u)); }

/* @routine $000E46
 * The first free object of the 32 at $FFB900, as $012B0A with group 1 and type 0. */
bool sor1_enemy_free(uint32_t *object) { return sor1_object_find(1u, 0u, object); }
