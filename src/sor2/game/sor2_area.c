/*
 * Moving objects inside the stage's walkable area (M2.2b).
 */
#include "sor2_game.h"

enum {
    AREA_TABLE = 0x00D890u, /* per stage word: offset to its list of rows */
    STAGE = 0xFFFC42u,
    SECTION = 0xFFFC44u,
    BOTTOM = 0xFFFC26u,
    X_MIN = 0xFFC0u, /* -$40 */
    X_MAX = 0x1000u,
    HELD_OFFSETS_SAME = 0x005692u,
    HELD_OFFSETS_OTHER = 0x00561Au,
    ROW_BYTES = 14u,
    OBJ_SCREEN_X = 0x02u,
    OBJ_SCREEN_Y = 0x06u,
    OBJ_ACTION = 0x0Cu,
    OBJ_FACING = 0x0Eu,
    OBJ_X = 0x20u,
    OBJ_Y = 0x24u,
    OBJ_VX = 0x40u,
    OBJ_VY = 0x44u,
    OBJ_STATE = 0x49u,
    OBJ_OFFSET_X = 0x5Au,
    OBJ_OFFSET_Y = 0x5Eu,
    OBJ_HELD = 0x86u,
};

static int16_t s16(uint16_t v) { return (int16_t)v; }

/*
 * @routine $00EDDC
 *
 * Move an object (A2) by its velocity and keep it inside the stage's
 * walkable area. X and Y are 16.16 fixed point at +$20/+$24, the velocity
 * at +$40/+$44 (cleared here once applied). The area is a row of the table
 * at $00D890: the word at $FFFC42 selects a list (an offset word at
 * $00D890 + it), and $FFFC44 * 8 selects a 14-byte row in the list (rows
 * overlap: the stride is 8):
 *   +$0  Y where a slanted edge starts      +$2  the top when +$A or +$4 applies
 *   +$4/+$6  X range of a left edge         +$8/+$A  X range of a right edge
 *   +$C  flags: bit 0 a left edge (bit 2: a plain wall at +$4), bit 1 a right edge
 * X stays between -$40 and $1000 and inside a slanted edge (its X at the
 * object's Y is the range end -/+ 2 * (Y - row +$0)); Y stays above
 * $FFFC26 + $D8 when moving down and below the row's top when moving up,
 * and keeps its old value when a slanted edge set X. The result goes to
 * +$20/+$24, and with the offsets at +$5A/+$5E to the screen position at
 * +$02/+$06. An object holding another (bit 5 of +$49, the held object at
 * +$86) that was clamped in X moves the held one to its own X less an
 * offset from the table at $005692 (both face the same way) or $00561A.
 *
 * Returns the flags its callers test: D5.B ("clamped": $FF when X was
 * clamped) and D3.B ("on_edge": $FF when an edge set X), and the D6.W
 * and D7.W it leaves for the enemy pass's caller (sor2_left_t): D7.W =
 * $FFFC44 * 8, D6.W = the row's flags, or, moving up, its +$04 (flags bit
 * 0) or +$0A (else bit 1). It leaves no other value a caller reads.
 */
sor2_area_t sor2_move_in_area(uint32_t obj) {
    sor2_area_t r = {0u, 0u, 0u, 0u};
    uint32_t list = AREA_TABLE + (uint32_t)(int32_t)s16(sor2_r16(STAGE));
    list += (uint32_t)(int32_t)s16(sor2_be16(sor2_data(list, 2u)));
    const uint16_t step = (uint16_t)(sor2_r16(SECTION) << 3);
    const uint8_t *const row = sor2_data(list + (uint32_t)(int32_t)s16(step), ROW_BYTES);
    const uint16_t flags = sor2_be16(row + 0x0C);
    r.d6 = flags;
    r.d7 = step;

    /* X: a left edge, the left limit, a right edge, the right limit. */
    const uint32_t x_long = sor2_r32(obj + OBJ_X) + sor2_r32(obj + OBJ_VX);
    uint16_t x = (uint16_t)(x_long >> 16);
    int left_done = 0; /* an edge decided X: no -$40 test */
    if ((flags & 0x01u) != 0u) {
        const uint16_t lo = sor2_be16(row + 4);
        if ((flags & 0x04u) != 0u) {
            if (s16(x) < s16(lo)) {
                x = lo;
                r.on_edge = 0xFFu;
                left_done = 1;
            }
        } else {
            const uint16_t hi = sor2_be16(row + 6);
            if (s16(x) >= s16(lo) && s16(x) < s16(hi)) {
                const uint16_t rise = (uint16_t)(sor2_r16(obj + OBJ_Y) - sor2_be16(row));
                const uint16_t edge = (uint16_t)(hi - (uint16_t)(rise + rise));
                if (s16(edge) < s16(X_MAX)) {
                    left_done = 1;
                    if (s16(x) <= s16(edge)) {
                        x = edge;
                        r.on_edge = 0xFFu;
                        r.clamped = 0xFFu;
                    }
                }
            }
        }
    }
    if (!left_done && s16(x) <= s16(X_MIN)) {
        x = X_MIN;
        r.clamped = 0xFFu;
    }
    int right_done = 0;
    if ((flags & 0x02u) != 0u) {
        const uint16_t lo = sor2_be16(row + 8);
        const uint16_t hi = sor2_be16(row + 0x0A);
        if (s16(x) >= s16(lo) && s16(x) < s16(hi)) {
            const uint16_t rise = (uint16_t)(sor2_r16(obj + OBJ_Y) - sor2_be16(row));
            const uint16_t edge = (uint16_t)((uint16_t)(rise + rise) + lo);
            if (s16(edge) < s16(X_MAX)) {
                right_done = 1;
                if (s16(x) >= s16(edge)) {
                    x = edge;
                    r.on_edge = 0xFFu;
                    r.clamped = 0xFFu;
                }
            }
        }
    }
    if (!right_done && s16(x) >= s16(X_MAX)) {
        x = X_MAX;
        r.clamped = 0xFFu;
    }
    const uint32_t new_x = (uint32_t)x << 16 | (x_long & 0xFFFFu);
    sor2_w32(obj + OBJ_X, new_x);
    sor2_w32(obj + OBJ_SCREEN_X, new_x + sor2_r32(obj + OBJ_OFFSET_X));
    sor2_w32(obj + OBJ_VX, 0u);

    /* The held object follows an X clamp. */
    if (r.clamped != 0u && (sor2_r8(obj + OBJ_STATE) & 0x20u) != 0u) {
        const uint32_t held = sor2_r32(obj + OBJ_HELD);
        const uint16_t facing = sor2_r16(obj + OBJ_FACING);
        const uint32_t offsets =
            ((facing ^ sor2_r16(held + OBJ_FACING)) & 1u) != 0u ? HELD_OFFSETS_OTHER : HELD_OFFSETS_SAME;
        const uint16_t index = (uint16_t)(((facing & 1u) + sor2_r16(obj + OBJ_ACTION)) * 2u);
        const uint16_t offset = sor2_be16(sor2_data(offsets + (uint32_t)(int32_t)s16(index), 2u));
        sor2_w16(held + OBJ_X, (uint16_t)(sor2_r16(obj + OBJ_X) - offset));
    }

    /* Y. */
    const uint16_t bottom = (uint16_t)(sor2_r16(BOTTOM) + 0xD8u);
    const uint32_t y_long = sor2_r32(obj + OBJ_Y) + sor2_r32(obj + OBJ_VY);
    uint16_t y = (uint16_t)(y_long >> 16);
    if ((sor2_r16(obj + OBJ_VY) & 0x8000u) == 0u) {
        if (s16(y) >= s16(bottom)) y = bottom;
    } else {
        uint16_t top = sor2_be16(row);
        const uint16_t x_now = sor2_r16(obj + OBJ_X);
        if ((flags & 0x01u) != 0u) {
            r.d6 = sor2_be16(row + 4);
            if (s16(r.d6) <= s16(x_now)) top = sor2_be16(row + 2);
        } else if ((flags & 0x02u) != 0u) {
            r.d6 = sor2_be16(row + 0x0A);
            if (s16(r.d6) <= s16(x_now)) top = sor2_be16(row + 2);
        }
        if (r.on_edge != 0u) y = sor2_r16(obj + OBJ_Y);
        if (s16(y) <= s16(top)) y = top;
    }
    const uint32_t new_y = (uint32_t)y << 16 | (y_long & 0xFFFFu);
    sor2_w32(obj + OBJ_Y, new_y);
    sor2_w32(obj + OBJ_SCREEN_Y, new_y + sor2_r32(obj + OBJ_OFFSET_Y));
    sor2_w32(obj + OBJ_VY, 0u);
    return r;
}
