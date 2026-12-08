/*
 * Enemy kind $2C (state table $01D58E, Stage 7, M2.2c): a chain of four
 * slots it shoots out ($01D9F0) and the state that spreads its chain
 * out and back with a hit probe ($01E08A).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,   /* word */
    OBJ_ANIM = 0x0Eu,    /* word; bit 0: faces left */
    OBJ_SLOT = 0x1Fu,    /* byte: the chain's first slot at $FFFA00 */
    OBJ_CE = 0xCEu,      /* word */
    OBJ_COUNT = 0xD0u,   /* word: frames of the spread */
    SLOTS = 0xFFFFFA00u, /* 32 bytes a slot */
    SPREAD = 0x01E626u,  /* words: the spread by frame */
};

/*
 * @routine $01D9F0
 *
 * A chain of four shots after `self` (A2) ($01DC24 four times, each
 * after the last; the original jumps to it for the fourth), the first
 * with animation $1E. Its callers ($01D942, $01D986, $01D9CA) read no
 * register it leaves.
 */
void sor2_kind44_add_shots(uint32_t self) {
    uint32_t a = sor2_kind44_add_shot(self, self);
    sor2_w16(a + OBJ_ANIM, 0x001Eu);
    a = sor2_kind44_add_shot(a, self);
    a = sor2_kind44_add_shot(a, self);
    (void)sor2_kind44_add_shot(a, self);
}

/*
 * A copy of $01E196 (rank 117 of the queue, lifted on its own by another
 * worker), which $01E08A jumps to: the chain from `part` (A0) across
 * from `self` (A2), at d = $50 - `q` (D1.W) - $0A ($01E1CA), then three
 * more slots at d / 4 steps ($01E1BA, the last fallen into).
 */
static void spread_chain(uint32_t self, uint32_t part, uint16_t q) {
    const uint16_t d = (uint16_t)(0x50u - q - 0x0Au);
    sor2_chain_place_x(self, part, d);
    const uint16_t step = (uint16_t)(d >> 2);
    uint16_t at = step;
    part = sor2_chain_next_x(self, part, at);
    at = (uint16_t)(at + step);
    part = sor2_chain_next_x(self, part, at);
    at = (uint16_t)(at + step);
    (void)sor2_chain_next_x(self, part, at);
}

/*
 * @routine $01E08A
 *
 * Kind $2C's state $18: the hit and hold reactions first ($00541A,
 * $00552C; taken: nothing more); a hit probe ($01E33E) at the chain's
 * first slot (+$1F, a signed byte, times 32 at $FFFA00); then +$D0 + 1
 * picks the spread: up to 9, the word at $01E626 + (9 - n) * 2; up to
 * $13, at (n - $0A) * 2; that word / $128 (DIVU, the quotient) spreads
 * the chain (a copy of $01E196). Past $13 the chain's slots are freed
 * ($00570A) and (the code at $01E034, in $01DF60) state 2 (animation 0),
 * +$CE and +$D0 0. The pass reads no register it leaves.
 */
void sor2_kind44_spread_state(uint32_t self) {
    if (sor2_hit_reaction(self) || sor2_hold_reaction(self)) return;
    const uint32_t part =
        SLOTS + (uint32_t)(int32_t)(int16_t)(uint16_t)((uint16_t)(int16_t)(int8_t)sor2_r8(self + OBJ_SLOT) << 5);
    sor2_chain_hit_probe(self, part);
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_COUNT) + 1u);
    sor2_w16(self + OBJ_COUNT, n);
    uint16_t at;
    if (n <= 9u) {
        at = (uint16_t)((uint16_t)(9u - n) << 1);
    } else if (n <= 0x13u) {
        at = (uint16_t)((uint16_t)(n - 0x0Au) << 1);
    } else {
        sor2_free_slot_chain(self);
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
        sor2_w16(self + OBJ_STATE, 0x0002u);
        sor2_w16(self + OBJ_CE, 0u);
        sor2_w16(self + OBJ_COUNT, 0u);
        return;
    }
    const uint16_t w = sor2_be16(sor2_data((uint32_t)((int32_t)SPREAD + (int16_t)at), 2u));
    spread_chain(self, part, (uint16_t)(w / 0x128u));
}
