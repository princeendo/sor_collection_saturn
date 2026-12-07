/*
 * Enemy kinds $16, $34 and $36 (table $01A976): a state that only waits
 * for its animation's end (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FLAGS_1E = 0x1Eu, /* bit 0: the animation's end */
    OBJ_MOVE = 0xCEu,     /* word: the move kind */
    OBJ_WAIT = 0xD0u,     /* word */
};

/*
 * @inside $01BBB4. Stand again: the animation 0 (facing kept), state 2,
 * +$CE and +$D0 cleared; the code at $01BBB4 that $01BAD4, $01BB80,
 * $01BDA6, $01BE08 and $01C07A end in.
 */
static void stand(uint32_t self) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_WAIT, 0u);
}

/*
 * @routine $01C07A
 *
 * The hit and hold reactions first ($00541A, $00552C), which end the
 * frame when they start one; then at the animation's end (bit 0 of +$1E)
 * it stands again ($01BBB4). The dispatcher reads no register it leaves.
 */
void sor2_kind16_anim_end_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) stand(self);
}
