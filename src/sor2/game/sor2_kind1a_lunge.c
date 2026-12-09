/*
 * Kind $1A enemies (state table $0184D2, Stage 2 on): the check before a
 * lunge (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_FLAGS_0A = 0x0Au, /* byte */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_X = 0x20u,        /* word: the shadow X */
    OBJ_SPEED_2A = 0x2Au, /* long */
    OBJ_SPEED_2E = 0x2Eu, /* long */
    OBJ_FLAGS_DE = 0xDEu, /* byte */
    CAMERA_X = 0xFFFFFC22u, /* word: added to an object's X for its screen X */
    NEAR_X = 0x50u,
};

/*
 * @routine $018BCE
 *
 * Kind $1A's state $1C. On screen (camera X + X +$20 not negative as a
 * signed word), it waits (bit 4 of +$DE set) unless the player it goes
 * for ($00F234) is within $50 in X; with no player in play it waits too.
 * Off screen to the left, or near, it starts: it faces the target (bit 0
 * of $00F234's D1, which is $0F, so facing left, when no player is in
 * play), bit 0 of +$DE and bit 7 of +$0A cleared, state $1E, animation
 * $1C, +$2A and +$2E cleared. It returns the D3.B it leaves, what the
 * last $00F234 leaves (sor2_target_d3); with +$DE bit 4 set the enemy
 * pass hands it to the next handler.
 */
uint8_t sor2_kind1a_lunge_check(uint32_t self) {
    const uint16_t screen_x = (uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    if ((screen_x & 0x8000u) == 0u) {
        const sor2_target_t t = sor2_pick_target(self);
        if (!t.found || t.dx > NEAR_X) {
            sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x10u));
            return sor2_target_d3(t);
        }
    }
    const sor2_target_t t = sor2_pick_target(self);
    const uint16_t face = t.found ? (uint16_t)(t.dirs & 1u) : 1u;
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
    sor2_w8(self + OBJ_FLAGS_0A, (uint8_t)(sor2_r8(self + OBJ_FLAGS_0A) & ~0x80u));
    sor2_w16(self + OBJ_STATE, 0x1Eu);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(face | 0x1Cu));
    sor2_w32(self + OBJ_SPEED_2A, 0u);
    sor2_w32(self + OBJ_SPEED_2E, 0u);
    return sor2_target_d3(t);
}
