/*
 * Kind $20 enemies (state table $0199C0): state $32, hovering for a
 * count of frames (M2.2c, Stage 2).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_MOVE_CE = 0xCEu,  /* word */
    OBJ_COUNT_D0 = 0xD0u, /* word */
};

/*
 * @routine $01A77E
 *
 * Kind $20 state $32: the hit and hold reactions ($00541A, $00552C;
 * taken: nothing more), the hover ($01A060), and +$D0 counts down; at 0
 * it stands (the code at $01A2F8: animation 0, state 2, +$CE and +$D0
 * cleared). The dispatcher reads no register it leaves.
 */
void sor2_kind20_hover_wait(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    sor2_kind32_hover(self);
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_COUNT_D0) - 1u);
    sor2_w16(self + OBJ_COUNT_D0, n);
    if (n != 0u) return;
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0x0001u));
    sor2_w16(self + OBJ_STATE, 0x0002u);
    sor2_w16(self + OBJ_MOVE_CE, 0u);
    sor2_w16(self + OBJ_COUNT_D0, 0u);
}
