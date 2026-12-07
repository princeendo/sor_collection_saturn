/*
 * Two player states of the grab moves (player state tables $00ACC0 ...):
 * the hold whose blow hits while the held enemy is not down, and a
 * landing that scores (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu,  /* bit 0: the animation's end */
    OBJ_FLAGS_49 = 0x49u,  /* bit 7 */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_HOLDING = 0x86u,   /* long: the object held */
    LANDING_POINTS = 0x00C97Bu, /* the end of three BCD bytes */
};

/*
 * @routine $00C750
 *
 * The hit reaction first ($00541A, which ends the frame when it starts
 * one). When the object held (+$86) is in state 6 or $0A (down), or at
 * the animation's end (bit 0 of +$1E), it stands again ($00C836);
 * otherwise the hit test ($004CBE, which the original jumps to) with
 * `d3`, the dispatcher's D3.B. The dispatcher ($00B47A, $00B516) reads
 * no register it leaves.
 */
void sor2_player_hold_hit_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    const uint16_t held_state = sor2_r16(sor2_r32(self + OBJ_HOLDING) + OBJ_STATE);
    if (held_state == 6u || held_state == 0x0Au || (sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) {
        sor2_leap_done(self);
        return;
    }
    sor2_hit_test(self, d3);
}

/*
 * @routine $00C97C
 *
 * Bit 7 of +$49 cleared. At the animation's end (bit 0 of +$1E): bit 7
 * set again, the points that end at $00C97B added to the score
 * ($001BB8) and it stands again ($00C836, which the original branches
 * to). Otherwise, on frame 1 (+$18), the height +$5E (long) is cleared.
 * The dispatcher ($00B47A, $00B516) reads no register it leaves.
 */
void sor2_player_land_score_state(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) == 0u) {
        if (sor2_r16(self + OBJ_FRAME) == 1u) sor2_w32(self + OBJ_HEIGHT, 0u);
        return;
    }
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    sor2_add_score(self, LANDING_POINTS);
    sor2_leap_done(self);
}
