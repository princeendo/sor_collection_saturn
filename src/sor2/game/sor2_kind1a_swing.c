/*
 * Enemy kind $1A (M2.2c): its state $1A handler, which the enemy
 * dispatcher ($00DD9E) reaches through the kind's state table at $0184D2
 * (a long a state, slot state / 2 - 1).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_ANIM_16 = 0x16u,  /* word: frames left on the animation frame */
    OBJ_FRAME = 0x18u,    /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu, /* bit 0: the animation has ended */
    SWING_FRAME = 0x0Au,
    SWING_SOUND = 0x043Au,
};

/*
 * @routine $018B7C
 *
 * State $1A of kind $1A (table $0184D2), an attack, with the
 * dispatcher's D3.B `d3`. The hit and hold reactions first ($00541A,
 * $00552C; taken: nothing more). Until its animation ends (bit 0 of
 * +$1E) the attack test ($004FB2), and sound $043A on frame +$18 = $0A
 * with +$16 = 1; at the end it stands (animation 0, keeping the facing
 * bit, state 2). The dispatcher reads no register it leaves.
 */
void sor2_kind1a_swing_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) {
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
        sor2_w16(self + OBJ_STATE, 2u);
        return;
    }
    sor2_enemy_hit_test(self, d3);
    if (sor2_r16(self + OBJ_ANIM_16) == 1u && sor2_r16(self + OBJ_FRAME) == SWING_FRAME) {
        sor2_sound_request(SWING_SOUND);
    }
}
