/*
 * Enemy kind $2C (table $01D58E; M2.2c, Stage 7 on): state $1C, its
 * chain of shots swung round it.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,   /* byte; bit 0: faces left */
    OBJ_SLOT = 0x1Fu,     /* byte: the chain's first slot at $FFFA00 */
    OBJ_TURNS = 0xCEu,    /* word: 0 while the swing widens */
    OBJ_REACH = 0xD0u,    /* word: the swing's reach */
    OBJ_ANGLE = 0xD2u,    /* word: the angle, 0 to $23 */
    SLOTS = 0xFFFFFA00u,  /* 32 bytes a slot */
    ANGLES = 0x01E646u,   /* signed bytes: the Y step by angle; +9 the X step */
    ANGLE_COUNT = 0x24u,
    REACH_STEP = 0x18u,
    REACH_MAX = 0x06E0u,
    REACH_MIN = 0x00A0u,
    X_OFFSET = 0x000B0000u,
};

static int32_t angle_byte(uint16_t at) {
    return (int32_t)(int8_t)*sor2_data(ANGLES + (uint32_t)(int32_t)(int16_t)at, 1u);
}

/*
 * @routine $01E230
 *
 * Kind $2C's state $1C: the hit and hold reactions first ($00541A,
 * $00552C; taken: nothing more); a hit probe ($01E33E) at the chain's
 * first slot (+$1F, a signed byte, times 32 at $FFFA00). The angle +$D2
 * turns one step (up facing left, down facing right; kept in 0 to $23).
 * The reach +$D0 grows by $18 while +$CE is 0 and shrinks by $18 after:
 * past $06E0 (signed) +$CE steps up and the reach is $06E0; below $A0 the
 * chain's slots are freed ($00570A) and (the code at $01E034, in $01DF60)
 * state 2 (animation 0), +$CE and +$D0 0. Otherwise the signed bytes at
 * $01E646 + angle (Y) and + 9 (X) times the reach (MULS), shifted right
 * 11 and 10, are the high words of the offsets: the first slot is placed
 * at them ($01E324, X + $000B0000, negated facing right), the next three
 * at 1/4, 2/4 and 3/4 of them ($01E314, the last fallen into). The pass
 * reads no register it leaves.
 */
void sor2_kind2c_chain_swing_state(uint32_t self) {
    if (sor2_hit_reaction(self) || sor2_hold_reaction(self)) return;
    uint32_t part =
        SLOTS + (uint32_t)(int32_t)(int16_t)(uint16_t)((uint16_t)(int16_t)(int8_t)sor2_r8(self + OBJ_SLOT) << 5);
    sor2_chain_hit_probe(self, part);
    const bool left = (sor2_r8(self + OBJ_FACING) & 0x01u) != 0u;
    uint16_t angle = (uint16_t)(sor2_r16(self + OBJ_ANGLE) + (left ? 1u : 0xFFFFu));
    if ((angle & 0x8000u) != 0u) {
        angle = (uint16_t)(angle + ANGLE_COUNT);
    } else if (angle >= ANGLE_COUNT) {
        angle = (uint16_t)(angle - ANGLE_COUNT);
    }
    sor2_w16(self + OBJ_ANGLE, angle);
    const uint16_t step = sor2_r16(self + OBJ_TURNS) == 0u ? REACH_STEP : (uint16_t)(0u - REACH_STEP);
    int16_t reach = (int16_t)(uint16_t)(sor2_r16(self + OBJ_REACH) + step);
    sor2_w16(self + OBJ_REACH, (uint16_t)reach);
    if (reach > (int16_t)REACH_MAX) {
        sor2_w16(self + OBJ_TURNS, (uint16_t)(sor2_r16(self + OBJ_TURNS) + 1u));
        reach = (int16_t)REACH_MAX;
        sor2_w16(self + OBJ_REACH, REACH_MAX);
    } else if (reach < (int16_t)REACH_MIN) {
        sor2_free_slot_chain(self);
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
        sor2_w16(self + OBJ_STATE, 0x0002u);
        sor2_w16(self + OBJ_TURNS, 0u);
        sor2_w16(self + OBJ_REACH, 0u);
        return;
    }
    const int32_t y = (angle_byte(angle) * reach) >> 11;
    const int32_t x = (angle_byte((uint16_t)(angle + 9u)) * reach) >> 10;
    const uint32_t dy = (uint32_t)(uint16_t)y << 16;
    const uint32_t dx = (uint32_t)(uint16_t)x << 16;
    const uint32_t x_off = left ? X_OFFSET : 0u - X_OFFSET;
    const uint32_t qy = (uint32_t)((int32_t)dy >> 2);
    const uint32_t qx = (uint32_t)((int32_t)dx >> 2);
    sor2_chain_place_xy(self, part, x_off, dy, dx);
    part = sor2_chain_next_xy(self, part, x_off, qy, qx);
    part = sor2_chain_next_xy(self, part, x_off, qy + qy, qx + qx);
    (void)sor2_chain_next_xy(self, part, x_off, qy + qy + qy, qx + qx + qx);
}
