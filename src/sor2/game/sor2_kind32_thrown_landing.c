/*
 * Enemy kind $32 (M2.2c-coverage): state $24 of its table $01F626, the
 * landing on its feet after a throw, which no recorded route runs.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_MOVE = 0xCEu,     /* word */
    OBJ_MOVE_D0 = 0xD0u,  /* word: frames left crouched */
};

/*
 * @routine $01FF0C
 *
 * State $24 of kind $32 (table $01F626), set by its fall ($01FFE2 in
 * $01FF3C) when it was thrown with +$48 bit 6 (+$D0 = $14). The hit and
 * hold reactions first ($00541A, $00552C; taken: nothing more). Then
 * +$D0 counts down; at 0 it stands (the code at $01FF20: animation 0,
 * state 2, +$CE and +$D0 cleared). The dispatcher reads no register it
 * leaves.
 */
void sor2_kind32_thrown_landing_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint16_t left = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, left);
    if (left != 0u) return;
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0x01u));
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
}
