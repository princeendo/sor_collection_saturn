/*
 * An enemy with no player to go for walks about (M2.2c): the code at
 * $00F088 that the enemy walk states jump to, and move kind 4, the tail
 * $00F1B4 of $00F0E0 that they jump into.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_ANIM = 0x0Eu,       /* word; bit 0 the facing */
    OBJ_X = 0x20u,          /* word: the shadow's X */
    OBJ_MOVE = 0xCEu,       /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,    /* word: the move's count */
    OBJ_MOVE_D2 = 0xD2u,    /* word: the way to walk */
    OBJ_MOVE_D4 = 0xD4u,
    OBJ_MOVE_D6 = 0xD6u,    /* word: the walk speed */
    CAMERA_X = 0xFFFFFC22u, /* word: added to an X, the screen X */
    STAND_ODDS = 0xA0u,     /* a random byte below this stands */
};

enum { SCREEN_MIDDLE = 0xA0, SCREEN_RIGHT = 0x140 }; /* screen X, signed */

/* The byte at `base` plus a random number below the byte at `range`
 * ($00F686), as a word (the original's ADD.B on a result below $100). */
static uint16_t draw(uint32_t self, uint32_t range, uint32_t base) {
    return (uint8_t)(sor2_random_below8(sor2_r8(self + range)) + sor2_r8(self + base));
}

/*
 * @inside $00F0E0 (its tail $00F1B4)
 *
 * Move kind 4 for `self` (A2): +$CE = 4, +$D6 drawn from +$F6 and +$F7,
 * +$D4 a random number below 2, +$D0 drawn from +$F4 and +$F5. It clears
 * C (the tail $00F114); the handlers that jump here return at once.
 */
void sor2_enemy_move4(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 4u);
    sor2_w16(self + OBJ_MOVE_D6, draw(self, 0xF7u, 0xF6u));
    sor2_w16(self + OBJ_MOVE_D4, sor2_random_below(2u));
    sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xF5u, 0xF4u));
}

/*
 * @routine $00F088
 *
 * `self` (A2) with no player to go for: with x its screen X ($FFFC22 +
 * +$20, a signed word), bit 0 of +$0E becomes 1 when x is at most $A0
 * and 0 above. Left of the screen (x < 0) it takes move kind 1 ($00F130)
 * walking way 2 (+$D2); right of it (x > $140) kind 1 walking way 6. On
 * the screen a random byte ($00F6B8) below $A0 gives move kind 0
 * ($00F11A), else kind 1. Every path clears C. The enemy walk states
 * ($013DAA, $015B04, $0165B2, $018752 and others) jump here, so their
 * dispatcher is its caller, and it reads no register or flag it leaves.
 */
void sor2_enemy_wander(uint32_t self) {
    const int16_t x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    const uint16_t bit = x > SCREEN_MIDDLE ? 0u : 1u;
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | bit));
    if (x < 0) {
        sor2_enemy_move1(self);
        sor2_w16(self + OBJ_MOVE_D2, 2u);
    } else if (x > SCREEN_RIGHT) {
        sor2_enemy_move1(self);
        sor2_w16(self + OBJ_MOVE_D2, 6u);
    } else if ((uint8_t)sor2_random() < STAND_ODDS) {
        sor2_enemy_move0(self);
    } else {
        sor2_enemy_move1(self);
    }
}
