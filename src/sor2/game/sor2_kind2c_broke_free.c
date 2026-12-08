/*
 * Enemy kind $2C (state table $01D58E, Stage 7, M2.2c-coverage): the
 * state after it breaks out of a player's hold (state $22).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_ANIM_END = 0x1Eu,  /* byte: bit 0, the animation ended */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 1, its attack hit */
    OBJ_HIT = 0x86u,       /* long: the player its attack hit ($004FB2) */
    OBJ_CE = 0xCEu,        /* word */
    OBJ_COUNT = 0xD0u,     /* word */
    HIT_ANIM = 0x001Au,    /* the hit player's animation */
};

/*
 * @routine $01E540
 *
 * Kind $2C's state $22, set when it breaks out of a hold ($01E4D6): the
 * hit and hold reactions first ($00541A, $00552C; taken: nothing more).
 * At the animation's end (+$1E bit 0; the code at $01E034, in $01DF60)
 * state 2 (animation 0, facing kept), +$CE and +$D0 0. Otherwise its
 * attack on the players ($004FB2, with the pass's D3.B `d3`); when it
 * hits (+$49 bit 1) the player it hit (+$86) shows animation $1A (its
 * facing kept). The pass reads no register it leaves.
 */
void sor2_kind2c_broke_free_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self) || sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_ANIM_END) & 0x01u) != 0u) {
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
        sor2_w16(self + OBJ_STATE, 0x0002u);
        sor2_w16(self + OBJ_CE, 0u);
        sor2_w16(self + OBJ_COUNT, 0u);
        return;
    }
    sor2_enemy_hit_test(self, d3);
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x02u) == 0u) return;
    const uint32_t hit = sor2_r32(self + OBJ_HIT);
    sor2_w16(hit + OBJ_ANIM, (uint16_t)((sor2_r16(hit + OBJ_ANIM) & 1u) | HIT_ANIM));
}
