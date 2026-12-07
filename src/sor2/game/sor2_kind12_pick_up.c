/*
 * Enemy kind $0C (M2.2c): a handler that the enemy dispatcher ($00DD9E)
 * reaches through its state table at $014426.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_VISIBLE = 0x1Eu,   /* byte; bit 0: the animation ended */
    OBJ_HELD = 0x38u,      /* word: the held item's kind */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
    ITEM_KIND = 0x3Cu,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/*
 * @routine $014AD6
 *
 * State $22 of kind $0C (table $014426). Until its animation ends (bit 0
 * of +$1E) only the hit and hold reactions ($00541A, $00552C). At the
 * end, with item kind $3C in +$38 it stands (animation 0, state 2);
 * with any other, +$CE = 0, +$D0 = 7, state $1E (the throw) and
 * animation $40. The dispatcher reads no register it leaves.
 */
void sor2_kind12_after_pick_up(uint32_t self) {
    if ((sor2_r8(self + OBJ_VISIBLE) & 0x01u) == 0u) {
        if (sor2_hit_reaction(self)) return;
        (void)sor2_hold_reaction(self);
        return;
    }
    if (sor2_r16(self + OBJ_HELD) == ITEM_KIND) {
        set_anim(self, 0x00u);
        sor2_w16(self + OBJ_STATE, 2u);
        return;
    }
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 7u);
    sor2_w16(self + OBJ_STATE, 0x1Eu);
    set_anim(self, 0x40u);
}
