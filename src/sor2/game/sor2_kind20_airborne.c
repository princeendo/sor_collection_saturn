/*
 * Enemy kind $20 (table $0199C0): its state in the air after a hit (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* bit 0 */
    OBJ_FLAGS_1E = 0x1Eu,  /* bit 0: the animation's end */
    OBJ_SPEED_Y = 0x2Eu,   /* long: the height's speed */
    OBJ_X_FINE = 0x40u,    /* word */
    OBJ_HEIGHT = 0x5Eu,    /* long; its word negative: above the ground */
    OBJ_DRIFT = 0x92u,     /* word: X drift, counted down */
    OBJ_C0 = 0xC0u,        /* long */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_WAIT = 0xD0u,      /* word */
    OBJ_D2 = 0xD2u,        /* word */
    OBJ_D6 = 0xD6u,        /* word */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    GRAVITY = 0x4000u,
};

/*
 * @routine $01A26E
 *
 * The state of kind $20 in the air: first the hit and hold reactions
 * ($00541A, $00552C), which end the frame when they start one. With the
 * drift +$92 not 0 it counts down by 1 and the new value moves the X
 * word +$40 (subtracted when facing left, bit 0 of +$0F, else added).
 * The height speed +$2E loses $4000 and the new speed is added to the
 * height +$5E (longs). When the height's word is not negative it is
 * cleared, and the object stands; above the ground it stands only at the
 * animation's end (bit 0 of +$1E). Standing: +$C0 = $FFFE8000, the
 * animation 0 (facing kept), state 2, +$CE = 8, +$D6 = $10, +$D2 =
 * $FFFC11 & 4, +$D0 = $14. The dispatcher reads no register it leaves.
 */
void sor2_kind20_airborne_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    uint16_t drift = sor2_r16(self + OBJ_DRIFT);
    if (drift != 0u) {
        drift = (uint16_t)(drift - 1u);
        sor2_w16(self + OBJ_DRIFT, drift);
        const uint16_t x = sor2_r16(self + OBJ_X_FINE);
        sor2_w16(self + OBJ_X_FINE,
                 (sor2_r8(self + OBJ_FACING) & 0x01u) != 0u ? (uint16_t)(x - drift) : (uint16_t)(x + drift));
    }
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y) - GRAVITY;
    sor2_w32(self + OBJ_SPEED_Y, speed);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + speed);
    if ((sor2_r16(self + OBJ_HEIGHT) & 0x8000u) == 0u) {
        sor2_w16(self + OBJ_HEIGHT, 0u);
    } else if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) == 0u) {
        return;
    }
    sor2_w32(self + OBJ_C0, 0xFFFE8000u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_MOVE, 8u);
    sor2_w16(self + OBJ_D6, 0x10u);
    sor2_w16(self + OBJ_D2, (uint16_t)(sor2_r8(FRAME_COUNT) & 0x04u));
    sor2_w16(self + OBJ_WAIT, 0x14u);
}
