/*
 * Kind $26's charge (table $012948, M2.2c): a run at the nearer player,
 * attacking on the way.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 */
    OBJ_FLAGS_1E = 0x1Eu,  /* byte: bit 0, the animation ended */
    OBJ_SPEED_2A = 0x2Au,  /* long */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_SPEED_Y = 0x44u,   /* long */
    OBJ_HIT = 0x49u,       /* byte: bit 1, hit a player */
    OBJ_WAIT_4A = 0x4Au,   /* byte */
    OBJ_WAIT_CB = 0xCBu,   /* byte */
    OBJ_STEP = 0xCEu,      /* word: the charge's step, 0-2 */
    OBJ_COUNT_D0 = 0xD0u,  /* word */
    OBJ_SPEED_FC = 0xFCu,  /* byte: the kind's speed */
};

/* The charge over: speeds, step and count cleared, animation $3E with
 * its facing, state $2E, +$CB = $B4, and the stage 6 sounds ($013A34). */
static void charge_over(uint32_t self) {
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w16(self + OBJ_STEP, 0u);
    sor2_w16(self + OBJ_COUNT_D0, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | 0x003Eu));
    sor2_w16(self + OBJ_STATE, 0x002Eu);
    sor2_w8(self + OBJ_WAIT_CB, 0xB4u);
    sor2_kind26_stage6_sounds();
}

/*
 * @routine $0134CC
 *
 * A state of kind $26 (table $012948) for `self` (A2): after the hit and
 * held reactions ($00541A, $00552C; taken: nothing more), step +$CE (the
 * word table at $0134E6):
 *  0: the target ($00F234; none: the charge is over). While the count
 *     +$D0, decremented, is not negative, nothing more. Then the X speed
 *     +$2A = s * $1000 + s * $800 with s the byte +$FC, facing left
 *     (+$0F bit 0) unless the target is not to the left (then the speed
 *     negated and facing right), step 1, +$D0 = |dX|;
 *  1: +$D0 less +$FC / $14 (DIVS); at or below 0 (unsigned) the charge
 *     is over. Else animation $3C with its facing once the animation has
 *     ended, +$40 = +$2A, the attack on the players ($004FB2, with the
 *     dispatcher's D3.B `d3`); when that hit (+$49 bit 1): over when
 *     +$4A is 0, else step 2 and the speeds cleared;
 *  2: the wait ($0127B4; while it runs nothing more), then over.
 * The dispatcher reads no register it leaves.
 */
void sor2_kind26_charge_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint16_t step = sor2_r16(self + OBJ_STEP);
    switch (step) {
    case 0u: {
        const sor2_target_t t = sor2_pick_target(self);
        if (!t.found) {
            charge_over(self);
            return;
        }
        const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_COUNT_D0) - 1u);
        sor2_w16(self + OBJ_COUNT_D0, n);
        if ((n & 0x8000u) == 0u) return;
        const uint32_t s = sor2_r8(self + OBJ_SPEED_FC);
        uint32_t speed = (s << 12) + (s << 11);
        sor2_w8(self + OBJ_FACING, (uint8_t)(sor2_r8(self + OBJ_FACING) | 0x01u));
        if ((t.dirs & 0x01u) == 0u) {
            speed = 0u - speed;
            sor2_w8(self + OBJ_FACING, (uint8_t)(sor2_r8(self + OBJ_FACING) & ~0x01u));
        }
        sor2_w32(self + OBJ_SPEED_2A, speed);
        sor2_w16(self + OBJ_STEP, 1u);
        sor2_w16(self + OBJ_COUNT_D0, t.dx);
        return;
    }
    case 1u: {
        const uint16_t q = (uint16_t)(sor2_r8(self + OBJ_SPEED_FC) / 0x14u);
        const uint16_t was = sor2_r16(self + OBJ_COUNT_D0);
        sor2_w16(self + OBJ_COUNT_D0, (uint16_t)(was - q));
        if (was <= q) {
            charge_over(self);
            return;
        }
        if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u)
            sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | 0x003Cu));
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));
        sor2_enemy_hit_test(self, d3);
        if ((sor2_r8(self + OBJ_HIT) & 0x02u) == 0u) return;
        if (sor2_r8(self + OBJ_WAIT_4A) == 0u) {
            charge_over(self);
            return;
        }
        sor2_w16(self + OBJ_STEP, 2u);
        sor2_w32(self + OBJ_SPEED_X, 0u);
        sor2_w32(self + OBJ_SPEED_Y, 0u);
        return;
    }
    case 2u:
        if (sor2_kind24_wait(self)) return;
        charge_over(self);
        return;
    default: {
        const uint32_t at = 0x0134E6u + (uint32_t)(uint16_t)(step * 2u);
        sor2_outside_slice(at + (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(at, 2u)));
        return;
    }
    }
}
