/*
 * Electra, enemy kind $10 (M2.2c): the handler for state $2A of her
 * table at $0158F8, which the enemy dispatcher ($00DD9E) reaches from
 * Stage 7 on.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_TAG = 0x0Au,        /* byte: bit 7 */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: the facing */
    OBJ_X = 0x20u,          /* word: the shadow's X */
    OBJ_SPEED_X = 0x2Au,    /* long */
    OBJ_SPEED_Y = 0x2Eu,    /* long */
    OBJ_DE = 0xDEu,         /* byte: bit 0, bit 4 waiting */
    CAMERA_X = 0xFFFFFC22u, /* word: added to an X, the screen X */
    RETURN_SOUND = 0x0208u,
};

/*
 * @routine $0162E0
 *
 * State $2A of Electra (kind $10): `self` (A2) waits off to the side.
 * On the screen (its screen X, $FFFC22 + +$20, not negative) with no
 * player ($00F234) or one more than $40 across, +$DE bit 4 is set and
 * she waits on. Otherwise, with the player $00F234 picks again, bit 0
 * of +$0E takes bit 0 of its bits (1 with no player: the original's D1
 * keeps $0F), +$DE bit 0 and +$0A bit 7 are cleared, animation | $32,
 * state $1E, both speeds +$2A, +$2E cleared, and sound $0208 (which
 * keeps D3). It returns the D3.B it leaves: that of the last $00F234
 * (sor2_target_d3), on every path.
 */
uint8_t sor2_electra_return_d3(uint32_t self) {
    const int16_t x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    if (x >= 0) {
        const sor2_target_t t = sor2_pick_target(self);
        if (!t.found || t.dx > 0x40u) {
            sor2_w8(self + OBJ_DE, (uint8_t)(sor2_r8(self + OBJ_DE) | 0x10u));
            return sor2_target_d3(t);
        }
    }
    const sor2_target_t t = sor2_pick_target(self);
    const uint16_t bit = t.found ? (uint16_t)(t.dirs & 1u) : 1u;
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | bit));
    sor2_w8(self + OBJ_DE, (uint8_t)(sor2_r8(self + OBJ_DE) & ~0x01u));
    sor2_w8(self + OBJ_TAG, (uint8_t)(sor2_r8(self + OBJ_TAG) & ~0x80u));
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | 0x32u));
    sor2_w16(self + OBJ_STATE, 0x1Eu);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_sound_request(RETURN_SOUND);
    return sor2_target_d3(t);
}
