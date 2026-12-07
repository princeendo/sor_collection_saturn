/*
 * Kind $20 enemies (state table $0199C0, Stage 2 on): stepping to a
 * height, falling (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left (the low byte is +$0F) */
    OBJ_ANIM_LO = 0x0Fu,  /* byte */
    OBJ_SPEED_2A = 0x2Au, /* long */
    OBJ_SPEED_2E = 0x2Eu, /* long */
    OBJ_SPEED_X = 0x40u,  /* long; the word at +$40 is its whole part */
    OBJ_OFFSET_Y = 0x5Eu, /* word */
    OBJ_GOAL_Y = 0xAAu,   /* word */
    OBJ_ANIM_DONE = 0x1Eu, /* byte; bit 0: the animation has ended */
    OBJ_C0 = 0xC0u,       /* long */
    OBJ_D0 = 0xD0u,       /* word */
    FALL_STEP = 0x3000u,
    SOUND_LAND = 0x043Bu,
};

/*
 * @routine $01A314
 *
 * Kind $20 stepping to its goal +$AA: a hit ($00541A) or a hold
 * ($00552C) takes over. When the goal equals +$5E: animation $36 (facing
 * kept), state $20, +$2A and +$2E cleared, sound $043B. Below +$5E
 * (unsigned): +$5E - 1. Above: the X speed's whole part +$40 = 1
 * (negated as a long when facing left, bit 0 of +$0F) and +$AA - 1. The
 * pass reads no register it leaves.
 */
void sor2_kind20_step_to_goal(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint16_t goal = sor2_r16(self + OBJ_GOAL_Y);
    const uint16_t y = sor2_r16(self + OBJ_OFFSET_Y);
    if (goal == y) {
        sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | 0x36u));
        sor2_w16(self + OBJ_STATE, 0x20u);
        sor2_w32(self + OBJ_SPEED_2A, 0u);
        sor2_w32(self + OBJ_SPEED_2E, 0u);
        sor2_sound_request(SOUND_LAND);
    } else if (goal < y) {
        sor2_w16(self + OBJ_OFFSET_Y, (uint16_t)(y - 1u));
    } else {
        sor2_w16(self + OBJ_SPEED_X, 1u);
        if ((sor2_r8(self + OBJ_ANIM_LO) & 1u) != 0u) sor2_w32(self + OBJ_SPEED_X, 0u - sor2_r32(self + OBJ_SPEED_X));
        sor2_w16(self + OBJ_GOAL_Y, (uint16_t)(goal - 1u));
    }
}

/*
 * @routine $01A722
 *
 * Kind $20 falling: a hit ($00541A) or a hold ($00552C) takes over. The
 * X speed's whole part +$40 = the word +$2A; the height +$5E += the long
 * +$2E, then +$2E -= $3000; a height whose whole part is not negative is
 * cut to 0 there (the fraction stays). When the animation has ended (bit
 * 0 of +$1E): it turns round (bit 0 of +$0F flipped), animation 0, state
 * $32, +$D0 = $F0 and +$C0 cleared. The pass reads no register it
 * leaves.
 */
void sor2_kind20_fall(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    sor2_w16(self + OBJ_SPEED_X, sor2_r16(self + OBJ_SPEED_2A));
    const uint32_t drop = sor2_r32(self + OBJ_SPEED_2E);
    sor2_w32(self + OBJ_OFFSET_Y, sor2_r32(self + OBJ_OFFSET_Y) + drop);
    sor2_w32(self + OBJ_SPEED_2E, drop - FALL_STEP);
    if ((sor2_r16(self + OBJ_OFFSET_Y) & 0x8000u) == 0u) sor2_w16(self + OBJ_OFFSET_Y, 0u);
    if ((sor2_r8(self + OBJ_ANIM_DONE) & 1u) == 0u) return;
    sor2_w8(self + OBJ_ANIM_LO, (uint8_t)(sor2_r8(self + OBJ_ANIM_LO) ^ 1u));
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 0x32u);
    sor2_w16(self + OBJ_D0, 0xF0u);
    sor2_w32(self + OBJ_C0, 0u);
}
