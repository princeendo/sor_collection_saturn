/*
 * The Stage 2 boss's parts (M2.2c): setting up a part object and moving
 * the sprite slots it chains at $FFFA00 (+$1F: the slot's index), from
 * $018D36 and on.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_X = 0x02u,       /* long, 16.16 (a slot's) */
    OBJ_Y = 0x06u,       /* long, 16.16 (a slot's) */
    OBJ_TILE = 0x0Au,    /* word */
    OBJ_KIND = 0x0Cu,    /* word */
    OBJ_LINK = 0x10u,    /* word: $FFFF for none */
    OBJ_FLAGS = 0x1Eu,   /* byte; bit 0: shown, bit 4: drawn this frame */
    OBJ_SLOT = 0x1Fu,    /* byte: the next slot's index at $FFFA00 */
    OBJ_SHADOW_X = 0x20u, /* long */
    OBJ_SHADOW_Y = 0x24u, /* long */
    OBJ_HEIGHT = 0x5Eu,  /* long */
    OBJ_STEP = 0xD4u,    /* word: steps left */
    OBJ_STEP_TIME = 0xD6u, /* word */
    SLOTS = 0xFFFFFA00u, /* the sprite slots, 32 bytes each */
    STEP_TABLE = 0x018E4Cu, /* per step: X and Y words */
};

/*
 * @routine $018D9A
 *
 * Set up the part `obj` (A0) at X `x` (D5) and Y `y` (D6), the
 * callers' longs: kind $38, +$1E = $1C, tile $06E0, no link, X at +$02,
 * Y at +$06, then +$1E bit 4 cleared. Its callers ($018D36 and others)
 * read A0, which it keeps, and nothing else.
 */
void sor2_part_setup(uint32_t obj, uint32_t x, uint32_t y) {
    sor2_w16(obj + OBJ_KIND, 0x0038u);
    sor2_w8(obj + OBJ_FLAGS, 0x1Cu);
    sor2_w16(obj + OBJ_TILE, 0x06E0u);
    sor2_w16(obj + OBJ_LINK, 0xFFFFu);
    sor2_w32(obj + OBJ_X, x);
    sor2_w32(obj + OBJ_Y, y);
    sor2_w8(obj + OBJ_FLAGS, (uint8_t)(sor2_r8(obj + OBJ_FLAGS) & ~0x10u));
}

/* The slot of index `index` (D0.B, sign-extended, times 32) at $FFFA00:
 * Y += dy, and X -= dx when `facing` (the caller's D5) has bit 0, else X
 * += dx. Returns the slot (A0), which the callers read next. */
static uint32_t nudge(uint8_t index, uint32_t facing, uint32_t dy, uint32_t dx) {
    const uint32_t slot = SLOTS + (uint32_t)(int32_t)(int16_t)(uint16_t)((uint16_t)(int16_t)(int8_t)index << 5);
    sor2_w32(slot + OBJ_Y, sor2_r32(slot + OBJ_Y) + dy);
    if ((facing & 1u) != 0u) {
        sor2_w32(slot + OBJ_X, sor2_r32(slot + OBJ_X) - dx);
    } else {
        sor2_w32(slot + OBJ_X, sor2_r32(slot + OBJ_X) + dx);
    }
    return slot;
}

/*
 * @routine $018FC6
 *
 * Move the slot of index `index` (D0.B) up 3 and 3 away from the facing
 * (`facing`, the caller's D5, bit 0: X - 3, else X + 3). Returns the slot
 * (A0); its callers ($018EE2, $018EF4, $018F54) read A0 and nothing else.
 */
uint32_t sor2_part_nudge_a(uint8_t index, uint32_t facing) { return nudge(index, facing, 0xFFFD0000u, 0x00030000u); }

/*
 * @routine $018FF4
 *
 * As $018FC6 with Y + 2 and X - (-3) (bit 0 of `facing`) or X + (-3).
 * Its callers ($018EEA, $018F02, $018F60) read A0 and nothing else.
 */
uint32_t sor2_part_nudge_b(uint8_t index, uint32_t facing) { return nudge(index, facing, 0x00020000u, 0xFFFD0000u); }

/*
 * @routine $019022
 *
 * As $018FC6 with Y + 1.5 and X -/+ 2.5. Its callers ($018F22, $018F36,
 * $018F6C) read A0 and nothing else.
 */
uint32_t sor2_part_nudge_c(uint8_t index, uint32_t facing) { return nudge(index, facing, 0x00018000u, 0x00028000u); }

/*
 * @routine $019050
 *
 * As $018FC6 with Y - 2.5 and X -/+ (-1.5). Its callers ($018F2A,
 * $018F44, $018F78) read A0 and nothing else.
 */
uint32_t sor2_part_nudge_d(uint8_t index, uint32_t facing) { return nudge(index, facing, 0xFFFD8000u, 0xFFFE8000u); }

/*
 * @routine $018F9E
 *
 * Clear bit 4 of the slot `slot`'s (A0) +$1E when its bit 0 is set. Its
 * callers ($018F58 and others) read A0, which it keeps, and nothing else.
 */
void sor2_part_unmark(uint32_t slot) {
    const uint8_t f = sor2_r8(slot + OBJ_FLAGS);
    if ((f & 0x01u) != 0u) sor2_w8(slot + OBJ_FLAGS, (uint8_t)(f & ~0x10u));
}

/*
 * @routine $018E1A
 *
 * The next step of `self` (A2): the step time +$D6 = $0F, +$D4 down by
 * one, and from the table at $018E4C at (+$D4 * 4) the X and Y words,
 * which go to the high words of D0 and D1 plus the shadow position (+$20,
 * +$24). Returns those, the height +$5E (D7) and +$D4 (D3.W), which the
 * callers ($018DE6, $018E08, $018E84) pass to $018C44; they set D2
 * themselves.
 */
sor2_part_step_t sor2_part_step(uint32_t self) {
    sor2_w16(self + OBJ_STEP_TIME, 0x000Fu);
    const uint16_t step = (uint16_t)(sor2_r16(self + OBJ_STEP) - 1u);
    sor2_w16(self + OBJ_STEP, step);
    const uint32_t at = (uint32_t)((int32_t)STEP_TABLE + (int16_t)(uint16_t)(step << 2));
    const uint8_t *p = sor2_data(at, 4u);
    sor2_part_step_t r;
    r.x = ((uint32_t)sor2_be16(p) << 16) + sor2_r32(self + OBJ_SHADOW_X);
    r.y = ((uint32_t)sor2_be16(p + 2) << 16) + sor2_r32(self + OBJ_SHADOW_Y);
    r.height = sor2_r32(self + OBJ_HEIGHT);
    r.step = step;
    return r;
}
