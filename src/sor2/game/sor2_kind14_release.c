/*
 * Enemy kind $14 (M2.2c): handlers that the enemy dispatcher ($00DD9E)
 * reaches through its state table at $01C110.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* bit 0: faces left */
    OBJ_VISIBLE = 0x1Eu,   /* byte; bit 0: the animation ended */
    OBJ_HELD = 0x38u,      /* word: the held item's kind */
    HELD_KEEP = 0x3Eu,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

static void flip_facing(uint32_t self) { sor2_w8(self + OBJ_FACING, (uint8_t)(sor2_r8(self + OBJ_FACING) ^ 0x01u)); }

/*
 * @routine $01D52A
 *
 * State $46 of kind $14 (table $01C110). Until its animation ends (bit 0
 * of +$1E) only the hit and hold reactions ($00541A, $00552C). At the
 * end: unless it holds item kind $3E (+$38), the linked object is knocked
 * off ($011BA2) with self's facing (+$0F bit 0) flipped around the call;
 * then it stands (animation 0, state 2). The dispatcher reads no register
 * it leaves.
 */
void sor2_kind14_release(uint32_t self) {
    if ((sor2_r8(self + OBJ_VISIBLE) & 0x01u) == 0u) {
        if (sor2_hit_reaction(self)) return;
        (void)sor2_hold_reaction(self);
        return;
    }
    if (sor2_r16(self + OBJ_HELD) != HELD_KEEP) {
        flip_facing(self);
        sor2_knock_off_linked(self);
        flip_facing(self);
    }
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
}
