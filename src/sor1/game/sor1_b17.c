/* Batch 17: whom an enemy goes for and what it carries, the camera's height, rows of
 * blocks, and small helpers of stages 4 to 8. */
#include "sor1_game.h"

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004 };

static uint16_t x_far(uint32_t player, uint32_t object) {
    const uint16_t d = (uint16_t)(sor1_r16(player + 0x10u) - sor1_r16(object + 0x10u));
    return (d & 0x8000u) != 0u ? (uint16_t)-d : d;
}

/* @routine $01753A
 * The player an object goes for (A1), kept in +$72; with +$66 set, the object at +$64.
 * With two players, kind 0 (+$5D) keeps the one it took first, the farther in X; kinds 1
 * and 2 take opposite ones by bit 0 of +$78, which changes when bit 0 of +$4B is set. */
uint32_t sor1_goes_for(uint32_t object) {
    if (sor1_r8(object + 0x66u) != 0u) return 0xFF0000u | sor1_r16(object + 0x64u);
    const uint8_t playing = sor1_r8(0xFFFF18u), kind = sor1_r8(object + 0x5Du);
    bool second = playing == 2u;
    if (playing > 2u) {
        if ((sor1_r8(object + 0x4Bu) & 1u) != 0u) sor1_w8(object + 0x78u, sor1_r8(object + 0x78u) ^ 1u);
        if (kind == 0u) {
            const uint8_t flags = sor1_r8(object + 0x74u);
            sor1_w8(object + 0x74u, flags | 1u);
            if ((flags & 1u) != 0u) return 0xFF0000u | sor1_r16(object + 0x72u);
            second = x_far(0xFFB880u, object) >= x_far(0xFFB800u, object);
        } else {
            second = ((sor1_r8(object + 0x78u) & 1u) != 0u) == (kind == 1u);
        }
    }
    sor1_w16(object + 0x72u, second ? 0xB880u : 0xB800u);
    return second ? 0xFFB880u : 0xFFB800u;
}

/* @routine $0178D0
 * Put the object `part` $14 before `of`, facing the same way, 4 in front in depth and
 * $34 up ($33 for frames 0 and $15 of `of`). */
void sor1_part_before(uint32_t part, uint32_t of) {
    const uint8_t left = sor1_r8(of + 9u) & 2u, frame = sor1_r8(of + 0x0Au);
    const uint16_t x = sor1_r16(of + 0x10u);
    sor1_w8(part + 9u, (uint8_t)((sor1_r8(part + 9u) & 0xFDu) | left));
    sor1_w16(part + 0x10u, (uint16_t)(left != 0u ? x - 0x14u : x + 0x14u));
    sor1_w16(part + 0x14u, (uint16_t)(sor1_r16(of + 0x14u) + 4u));
    sor1_w16(part + 0x18u, (uint16_t)(sor1_r16(of + 0x18u) - (frame == 0u || frame == 0x15u ? 0x33u : 0x34u)));
}

/* @routine $0092F0
 * Count an enemy off: one less at $FFFB1E, $FFFA68 and $FFFA6F, one more at $FFFA70. As
 * $FFFA68 comes to 0, clear $FFFA61-$FFFA64; when none is left at $FFFB1E and bit 3 of
 * $FFFA05 is set, clear $FFFA05 and $FFFB14. */
void sor1_enemy_off(void) {
    const uint16_t left = (uint16_t)(sor1_r16(0xFFFB1Eu) - 1u);
    const uint8_t here = (uint8_t)(sor1_r8(0xFFFA68u) - 1u);
    sor1_w16(0xFFFB1Eu, left);
    sor1_w8(0xFFFA70u, sor1_r8(0xFFFA70u) + 1u);
    sor1_w8(0xFFFA68u, here);
    if (here == 0u) {
        sor1_w8(0xFFFA61u, 0u);
        sor1_w16(0xFFFA62u, 0u);
        sor1_w8(0xFFFA64u, 0u);
    }
    sor1_w8(0xFFFA6Fu, sor1_r8(0xFFFA6Fu) - 1u);
    if ((sor1_r8(0xFFFA05u) & 8u) != 0u && left == 0u) {
        sor1_w8(0xFFFA05u, 0u);
        sor1_w16(0xFFFB14u, 0u);
    }
}

/* @routine $00F482
 * Within $40 of its target (+$42) in X an object goes to state 7: true. */
bool sor1_near_state_7(uint32_t object) {
    if (x_far(0xFF0000u | sor1_r16(object + 0x42u), object) >= 0x40u) return false;
    sor1_w16(object + 0x30u, 0x0700u);
    return true;
}

/* @routine $01792C
 * A speed in X of `pixels` (4 here), to the left when +$60 is set. */
void sor1_speed_60(uint32_t object, uint16_t pixels) {
    const uint32_t speed = (uint32_t)pixels << 16;
    sor1_w32(object + 0x1Cu, sor1_r8(object + 0x60u) != 0u ? 0u - speed : speed);
}

/* @routine $017942
 * The same the other way. */
void sor1_speed_60_back(uint32_t object, uint16_t pixels) {
    const uint32_t speed = (uint32_t)pixels << 16;
    sor1_w32(object + 0x1Cu, sor1_r8(object + 0x60u) == 0u ? 0u - speed : speed);
}

/* @routine $017954
 * A speed in depth of one pixel: away while +$52 is under $20, then nearer, and the
 * other way round when +$61 is set. */
void sor1_speed_61(uint32_t object) {
    const bool away = (sor1_r16(object + 0x52u) < 0x20u) != (sor1_r8(object + 0x61u) != 0u);
    sor1_w32(object + 0x20u, away ? 0xFFFF0000u : 0x00010000u);
}

/* @routine $018ECA
 * While $FFFA14 is set, shake a plane's Y (+$E): every $FFFA13 frames ($FFFA12) a step
 * ($FFFB36) of the table at $018F2C, steps 1 and 2. Then, once ($FFFA16), take plane B's
 * +$26 from the table at $018F20, by $FFFF04, and set $FFFA15. */
void sor1_floor_shake(uint32_t plane) {
    if (sor1_r8(0xFFFA14u) == 0u) return;
    const uint8_t left = (uint8_t)(sor1_r8(0xFFFA12u) - 1u);
    sor1_w8(0xFFFA12u, left != 0u ? left : sor1_r8(0xFFFA13u));
    if (left != 0u) return;
    const uint16_t step = (uint16_t)(sor1_r16(0xFFFB36u) + 1u);
    sor1_w16(0xFFFB36u, step);
    if (step < 3u) {
        sor1_w8(0xFFFA27u, 1u);
        sor1_w16(plane + 0x0Eu, (uint16_t)(sor1_r16(plane + 0x0Eu) + sor1_be16(sor1_data(0x018F2Cu + step * 2u, 2u))));
        return;
    }
    sor1_w8(0xFFFA14u, 0u);
    if (sor1_r8(0xFFFA16u) != 0u) return;
    sor1_w8(0xFFFA16u, 1u);
    sor1_w8(0xFFFA15u, 1u);
    sor1_w16(0xFFE126u, sor1_be16(sor1_data(0x018F20u + sor1_r16(0xFFFF04u) * 2u, 2u)));
}

/* @routine $018FE8
 * How far the camera moves in Y (+$16, at most 4 pixels) to keep the players' screen Y
 * (+$2C) between $78 and $A8. With both in the game and one over each line, it follows
 * the lower. */
void sor1_camera_follow_y(uint32_t plane) {
    enum { TOP = 0x780000, BOTTOM = 0xA80000, MOST = 0x40000 };
    const uint8_t playing = sor1_r8(0xFFFF18u);
    const uint32_t first = sor1_r32(0xFFB82Cu), second = sor1_r32(0xFFB8ACu);
    uint32_t low, high;
    if (playing == 3u) {
        low = first < second ? first : second;
        high = first < second ? second : first;
    } else if ((playing & 3u) != 0u) {
        low = high = (playing & 1u) != 0u ? first : second;
    } else {
        return;
    }
    const int32_t up = (int32_t)(low - TOP), down = (int32_t)(high - BOTTOM);
    if (low >= TOP && high < BOTTOM) return;
    int32_t move;
    if (low >= TOP) {
        move = (uint32_t)down < (uint32_t)up ? down : up; /* a player above the screen is far down */
    } else {
        move = down > up ? down : up;
    }
    if (move < -MOST) move = -MOST;
    if (move > MOST) move = MOST;
    sor1_w32(plane + 0x16u, (uint32_t)move);
}

static void plane_masks(uint32_t plane) {
    sor1_w16(plane + 2u, sor1_r16(plane + 2u) & 0x3FFFu);
    sor1_w16(plane + 6u, sor1_r16(plane + 6u) & 0x3FFFu);
}

/* @routine $0190AA
 * Move the camera's Y (+$E, the last one at +$12) by +$16, unless that reaches +$26 or
 * +$22. */
void sor1_camera_move_y(uint32_t plane) {
    const uint32_t before = sor1_r32(plane + 0x0Eu), y = before + sor1_r32(plane + 0x16u);
    const bool inside = (int32_t)sor1_r32(plane + 0x26u) < (int32_t)y && (int32_t)sor1_r32(plane + 0x22u) > (int32_t)y;
    sor1_w32(plane + 0x12u, before);
    if (inside) sor1_w32(plane + 0x0Eu, y);
    plane_masks(plane);
}

/* @routine $0194E4
 * The same, but stop at +$26 and +$22. */
void sor1_camera_stop_y(uint32_t plane) {
    const int32_t lowest = (int32_t)sor1_r32(plane + 0x26u), highest = (int32_t)sor1_r32(plane + 0x22u);
    const uint32_t before = sor1_r32(plane + 0x0Eu);
    int32_t y = (int32_t)(before + sor1_r32(plane + 0x16u));
    if (lowest >= y) y = lowest;
    else if (highest <= y) y = highest;
    sor1_w32(plane + 0x12u, before);
    sor1_w32(plane + 0x0Eu, (uint32_t)y);
    plane_masks(plane);
}

/* @routine $01951A
 * Queue a row of 32 blocks named in the map at `map`: its place, their count less one,
 * their upper cells, then their lower ones. Returns the end of the upper cells (A3),
 * where the loop at $018BBE goes on. */
uint32_t sor1_row_add(uint32_t queue, uint16_t place, uint32_t plane, uint32_t map) {
    const uint32_t art = sor1_r32(plane + 0x32u);
    const uint8_t *blocks = sor1_data(map, 32u);
    sor1_w16(queue, place);
    sor1_w16(queue + 2u, 31u);
    queue += 4u;
    for (uint32_t i = 0; i < 32u; i++, queue += 4u) {
        const uint8_t *cells = sor1_data(art + blocks[i] * 8u, 8u);
        sor1_w32(queue, sor1_be32(cells));
        sor1_w32(queue + 0x80u, sor1_be32(cells + 4));
    }
    return queue;
}

/* @routine $00763C
 * Set bit 7 of an object's +1. */
void sor1_flag_1_7(uint32_t object) { sor1_w8(object + 1u, sor1_r8(object + 1u) | 0x80u); }

/* @routine $007424
 * Give `other` +$7D of 1; but for an object of type $45 whose +$40 is 0, clear the
 * +$7C and +$7E of `other`. */
void sor1_hit_45(uint32_t object, uint32_t other) {
    if (sor1_r8(object) != 0x45u || sor1_r8(object + 0x40u) != 0u) {
        sor1_w8(other + 0x7Du, 1u);
        return;
    }
    sor1_w16(other + 0x7Eu, 0u);
    sor1_w8(other + 0x7Cu, 0u);
}

/* @routine $0140CE
 * Give an object the tile word `tile` (+$E) and start animation `offset` of its own list
 * (+4). */
void sor1_tile_animation(uint32_t object, uint16_t tile, uint16_t offset) {
    sor1_w16(object + 0x0Eu, tile);
    sor1_animation_start(object, sor1_r32(object + 4u), offset);
}

/* @routine $01221E
 * A line of `count` cells at `to` from the characters at `text`: `first` added to each,
 * but for 0, $FB, $FC and $FD, which have cells of their own; $FE fills the rest with
 * `fill`. Returns the address after the characters read (A1). */
uint32_t sor1_text_line(uint32_t text, uint32_t to, uint32_t count, uint16_t first, uint16_t fill) {
    for (; count != 0u; count--, to += 2u) {
        const uint8_t character = sor1_data(text++, 1u)[0];
        uint16_t cell;
        if (character == 0xFEu) {
            for (; count != 0u; count--, to += 2u) sor1_w16(to, fill);
            break;
        }
        switch (character) {
        case 0x00u: cell = 0x86D7u; break;
        case 0xFBu: cell = 0x87E7u; break;
        case 0xFCu: cell = 0x87EDu; break;
        case 0xFDu: cell = 0x87EEu; break;
        default: cell = (uint16_t)(character + first); break;
        }
        sor1_w16(to, cell);
    }
    return text;
}

/* @routine $012D9E
 * The time (+$54) a text stays: $5A frames, or $B4 when bit 7 of $FFFF44 is set. */
void sor1_text_time(uint32_t object) {
    sor1_w16(object + 0x54u, (sor1_r8(0xFFFF44u) & 0x80u) != 0u ? 0xB4u : 0x5Au);
}

/* @routine $00808C
 * Fill `last_row` + 1 rows of `last_column` + 1 cells of a plane with `cell`, from the VDP
 * command `command`. */
void sor1_cells_fill(uint32_t command, uint32_t last_column, uint32_t last_row, uint16_t cell) {
    for (uint32_t row = 0; row <= last_row; row++, command += 0x00800000u) {
        sor1_dev_write(VDP_CTRL, command, 4u);
        for (uint32_t i = 0; i <= last_column; i++) sor1_dev_write(VDP_DATA, cell, 2u);
    }
}

/* @routine $013EBC
 * The strength (+$33, +$34) of an enemy, by the difficulty. */
void sor1_strength_13ebc(uint32_t enemy) {
    const uint8_t *row = sor1_data(0x013ED0u + sor1_r16(0xFFFFC6u) * 2u, 2u);
    sor1_w8(enemy + 0x33u, row[0]);
    sor1_w8(enemy + 0x34u, row[1]);
}

/* @routine $014048
 * Turn an object (bit 1 of the word +8) to the one it aims at (+$5C). */
void sor1_aim_turn(uint32_t object) {
    const uint32_t way = sor1_r32(sor1_r16(object + 0x5Cu) + 0x10u) - sor1_r32(object + 0x10u);
    sor1_w16(object + 8u, (uint16_t)((sor1_r16(object + 8u) & 0xFFFCu) | ((way & 0x80000000u) != 0u ? 2u : 0u)));
}
