/*
 * SoR2 native game logic: the chain that enemy kind $18 throws (M2.2c,
 * Stage 4 on). Its head is an item object at $FFF700 of kind $18, state
 * $22 (table $016B6A), which the item pass ($010AF0) runs.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_FLAGS_1E = 0x1Eu,  /* byte */
    OBJ_X = 0x20u,         /* long */
    OBJ_Y = 0x24u,         /* long; its high word the Y */
    OBJ_FLAGS_49 = 0x49u,  /* byte */
    OBJ_TIMER_4C = 0x4Cu,  /* word: frames left */
    OBJ_OWNER = 0x78u,     /* long: the kind $18 enemy that threw it */
    CHAIN_STEPS = 6u,
};

/*
 * @routine $01722A
 *
 * The chain's head `self` (A2): +$4C counts down; at 0 its chain of
 * slots is freed ($00570A) and it leaves play (+$00 word, +$49 and +$1E
 * 0). Else six steps of its slot chain ($017274), each from the slot the
 * last returned (the first from self), then self takes its owner's (+$78)
 * shadow +$20 and +$24, one lower (+$24 word + 1). The item pass reads
 * no register it leaves.
 */
void sor2_kind24_chain_head_state(uint32_t self) {
    const uint16_t left = (uint16_t)(sor2_r16(self + OBJ_TIMER_4C) - 1u);
    sor2_w16(self + OBJ_TIMER_4C, left);
    if (left == 0u) {
        sor2_free_slot_chain(self);
        sor2_w16(self + OBJ_STATE, 0u);
        sor2_w8(self + OBJ_FLAGS_49, 0u);
        sor2_w8(self + OBJ_FLAGS_1E, 0u);
        return;
    }
    uint32_t obj = self;
    for (unsigned i = 0; i < CHAIN_STEPS; i++) obj = sor2_kind24_chain_step(self, obj);
    const uint32_t owner = sor2_r32(self + OBJ_OWNER);
    sor2_w32(self + OBJ_X, sor2_r32(owner + OBJ_X));
    sor2_w32(self + OBJ_Y, sor2_r32(owner + OBJ_Y));
    sor2_w16(self + OBJ_Y, (uint16_t)(sor2_r16(self + OBJ_Y) + 1u));
}
