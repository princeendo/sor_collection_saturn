/*
 * Enemy kind $22 (M2.2c): two of its waiting states, which the enemy
 * dispatcher ($00DD9E) reaches through the kind's state table at $01751C
 * (a long a state, slot state / 2 - 1).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_X = 0x20u,        /* word */
    OBJ_FLAGS_49 = 0x49u, /* bit 7: a candidate */
    OBJ_CE = 0xCEu,       /* word */
    OBJ_D0 = 0xD0u,       /* word: a countdown */
    OBJ_D2 = 0xD2u,       /* word */
    OBJ_FLAGS_DE = 0xDEu, /* bit 0 */
    CAMERA_X = 0xFFFFFC22u, /* word: added to an object's X for its screen X */
    WAKE_RANGE_X = 0xA0u, /* |dX| up to this wakes it */
};

static const int16_t WAKE_SCREEN_X = 0x10; /* screen X left of which it wakes */

/*
 * @routine $0183C6
 *
 * State $38 of kind $22 (table $01751C): `self` (A2) counts +$D0 down;
 * at 0 it takes state $3A with +$D2 = 0. The dispatcher reads no register
 * it leaves.
 */
void sor2_kind22_count_to_3a(uint32_t self) {
    const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_D0) - 1u);
    sor2_w16(self + OBJ_D0, count);
    if (count != 0u) return;
    sor2_w16(self + OBJ_STATE, 0x3Au);
    sor2_w16(self + OBJ_D2, 0u);
}

/*
 * @routine $017BAC
 *
 * State $16 of kind $22 (table $01751C): `self` (A2) waits. It wakes when
 * its screen X (+$20 + $FFFC22, a word) is below $10 (signed), or when the
 * target ($00F234) is at |dX| up to $A0: animation 0 (keeping the facing
 * bit), state 2, +$CE and +$D0 0, +$DE bit 0 cleared, +$49 bit 7 set. The
 * dispatcher reads no register it leaves.
 */
void sor2_kind22_wait_to_wake(uint32_t self) {
    const int16_t screen_x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    if (screen_x >= WAKE_SCREEN_X) {
        const sor2_target_t t = sor2_pick_target(self);
        if (!t.found || t.dx > WAKE_RANGE_X) return;
    }
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_D0, 0u);
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
}
