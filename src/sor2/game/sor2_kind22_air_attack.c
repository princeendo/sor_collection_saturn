/*
 * Kind $22's attack from the air (table $01751C, M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FRAME = 0x18u,    /* word */
    OBJ_FLAGS_1E = 0x1Eu, /* byte: bit 0, the animation ended */
};

/*
 * @routine $017FC4
 *
 * A state of kind $22 (table $01751C) for `self` (A2): after the hit and
 * held reactions ($00541A, $00552C; taken: nothing more), at animation
 * frame 1 one frame in the air ($018000); then when the animation has
 * ended (+$1E bit 0) state $20 and animation $20 with its facing. The
 * dispatcher reads no register it leaves.
 */
void sor2_kind22_air_attack_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (sor2_r16(self + OBJ_FRAME) == 1u) sor2_kind22_air(self);
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) == 0u) return;
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | 0x0020u));
    sor2_w16(self + OBJ_STATE, 0x0020u);
}
