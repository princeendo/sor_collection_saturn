/*
 * Move kinds the Stage 1 boss handlers (Barbon $015058, Electra $015B04)
 * set by jumping into the tails of the enemy move code at $00F0E0 and
 * $00F212 (M2.2b). Each tail ends at $00F114, which clears C and returns
 * to the handler's caller; the handlers return at once after them.
 */
#include "sor2_game.h"

enum {
    OBJ_MOVE = 0xCEu,    /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u, /* word: the move's timings and ways */
    OBJ_MOVE_D4 = 0xD4u,
    OBJ_MOVE_D6 = 0xD6u,
};

/* The byte at `base` plus a random number below the byte at `range`
 * ($00F686), as a word (the original's ADD.B on a result below $100). */
static uint16_t draw(uint32_t self, uint32_t range, uint32_t base) {
    return (uint8_t)(sor2_random_below8(sor2_r8(self + range)) + sor2_r8(self + base));
}

/*
 * @inside $00F0E0 (its tail $00F11A)
 *
 * Move kind 0 for `self` (A2): +$CE = 0, +$D0 drawn from +$E6 and +$E7.
 */
void sor2_enemy_move0(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xE7u, 0xE6u));
}

/*
 * @inside $00F0E0 (its tail $00F182)
 *
 * Move kind 3 for `self` (A2): +$CE = 3, +$D0 drawn from +$F1 and +$F2,
 * +$D4 from +$EF and +$F0, +$D6 = +$F3.
 */
void sor2_enemy_move3(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 3u);
    sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xF2u, 0xF1u));
    sor2_w16(self + OBJ_MOVE_D4, draw(self, 0xF0u, 0xEFu));
    sor2_w16(self + OBJ_MOVE_D6, sor2_r8(self + 0xF3u));
}

/*
 * @inside $00F212
 *
 * Move kind 6 for `self` (A2): +$CE = 6, +$D6 = $18, +$D0 = $1E, +$D4 a
 * random number below 3 ($00F6A0), less 1 (-1, 0 or 1).
 */
void sor2_enemy_move6(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 6u);
    sor2_w16(self + OBJ_MOVE_D6, 0x18u);
    sor2_w16(self + OBJ_MOVE_D0, 0x1Eu);
    sor2_w16(self + OBJ_MOVE_D4, (uint16_t)(sor2_random_below(3u) - 1u));
}
