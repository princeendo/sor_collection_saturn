/*
 * Enemy kinds $16, $34 and $36 (M2.2c): their state $3A handler, which
 * the enemy dispatcher ($00DD9E) reaches through the kinds' state table
 * at $01A976 (a long a state, slot state / 2 - 1).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_FLAGS_0A = 0x0Au, /* bit 7 */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_X = 0x20u,        /* word */
    OBJ_SPEED_X = 0x2Au,  /* long */
    OBJ_SPEED_Z = 0x2Eu,  /* long */
    OBJ_FLAGS_49 = 0x49u, /* bit 7: a candidate */
    OBJ_FLAGS_DE = 0xDEu, /* bit 0; bit 4: no move by speed after the handler */
    CAMERA_X = 0xFFFFFC22u, /* word: added to an object's X for its screen X */
    WAKE_RANGE_X = 0x60u, /* |dX| up to this wakes it */
};

static const int16_t WAKE_SCREEN_X = 0x10; /* screen X left of which it wakes */

/*
 * @routine $01C092
 *
 * State $3A of kind $16 (table $01A976, also kinds $34 and $36): `self`
 * (A2) waits. It wakes when its screen X (+$20 + $FFFC22, a word) is
 * below $10 (signed), or when the target ($00F234) is at |dX| up to $60:
 * +$DE bit 0 and +$0A bit 7 cleared, +$49 bit 7 set, state $2C,
 * animation | $20, speeds +$2A and +$2E 0. Otherwise (no target, or one
 * farther) +$DE bit 4 is set. It returns the D3.B it leaves: what
 * $00F234 leaves when it ran (sor2_target_d3), else `d3`; with +$DE bit 4
 * set the enemy pass hands it to the next handler.
 */
uint8_t sor2_kind16_lurk_state(uint32_t self, uint8_t d3) {
    const int16_t screen_x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    if (screen_x >= WAKE_SCREEN_X) {
        const sor2_target_t t = sor2_pick_target(self);
        d3 = sor2_target_d3(t);
        if (!t.found || t.dx > WAKE_RANGE_X) {
            sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x10u));
            return d3;
        }
    }
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
    sor2_w8(self + OBJ_FLAGS_0A, (uint8_t)(sor2_r8(self + OBJ_FLAGS_0A) & ~0x80u));
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    sor2_w16(self + OBJ_STATE, 0x2Cu);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | 0x20u));
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0u);
    return d3;
}
