/*
 * Enemy kind $2C (state table $01D58E, Stage 7, M2.2c-coverage): the
 * chain it shoots up and out at a player off the ground (state $1A), and
 * the chain's slots placed in depth ($01E20C, $01E21C).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_SCREEN_Y = 0x06u, /* long: a slot's screen Y */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_LINK = 0x1Fu,     /* byte: the chain's next (first) slot at $FFFA00 */
    OBJ_Y = 0x24u,        /* long: depth, 16.16 */
    OBJ_CE = 0xCEu,       /* word */
    OBJ_COUNT = 0xD0u,    /* word: frames of the shot */
    SLOTS = 0xFFFFFA00u,  /* 32 bytes a slot */
    SPREAD = 0x01E626u,   /* words: the spread by frame */
    PART_Y_OFFSET = 0x0044u,
    SPREAD_X = 0x0128u,   /* the spread word's divisor across */
    SPREAD_Y = 0x0159u,   /* and in depth */
    REACH_Y = 0x0080u,
};

/* The slot +$1F (a signed byte) names: $FFFA00 + it * 32 (a word). */
static uint32_t slot_of(uint32_t obj) {
    return SLOTS + (uint32_t)(int32_t)(int16_t)(uint16_t)((uint16_t)(int16_t)(int8_t)sor2_r8(obj + OBJ_LINK) << 5);
}

/*
 * @routine $01E21C
 *
 * Place the slot `part` (A0) of `self` (A2) above it in depth: its screen
 * Y +$06 = self's Y +$24 - ((`d` (D0.W) + $44) << 16). Its caller
 * ($01E1F2) reads A0 afterwards, which it does not change, and no other
 * register (D0 is its own).
 */
void sor2_chain_place_y(uint32_t self, uint32_t part, uint16_t d) {
    const uint32_t off = (uint32_t)(uint16_t)(d + PART_Y_OFFSET) << 16;
    sor2_w32(part + OBJ_SCREEN_Y, (0u - off) + sor2_r32(self + OBJ_Y));
}

/*
 * @routine $01E20C
 *
 * The next slot of the chain from `obj` (A0; +$1F), placed as $01E21C
 * places it, which it falls into. Returns that slot (A0), which its
 * callers ($01E1FC, $01E204, and the code before it, which falls into
 * it) pass to the next call; they read no other register it leaves.
 */
uint32_t sor2_chain_next_y(uint32_t self, uint32_t obj, uint16_t d) {
    const uint32_t part = slot_of(obj);
    sor2_chain_place_y(self, part, d);
    return part;
}

/* $01E1E6: the chain from `part` in depth, with d = $80 - `q` - $44:
 * `part` at d ($01E21C), then the next three slots ($01E20C, the last
 * fallen into) at d / 4, 2 * (d / 4) and 3 * (d / 4) (words; d / 4 a
 * logical shift). */
static void spread_y(uint32_t self, uint32_t part, uint16_t q) {
    const uint16_t d = (uint16_t)(REACH_Y - q - PART_Y_OFFSET);
    sor2_chain_place_y(self, part, d);
    const uint16_t step = (uint16_t)(d >> 2);
    uint16_t at = step;
    part = sor2_chain_next_y(self, part, at);
    at = (uint16_t)(at + step);
    part = sor2_chain_next_y(self, part, at);
    at = (uint16_t)(at + step);
    (void)sor2_chain_next_y(self, part, at);
}

/*
 * @routine $01E100
 *
 * Kind $2C's state $1A, its chain shot up at a player off the ground
 * ($01D9F0's move kind $0C, from level 5): the hit and hold reactions
 * first ($00541A, $00552C; taken: nothing more); a hit probe ($01E33E)
 * at the chain's first slot (+$1F, a signed byte, times 32 at $FFFA00);
 * then +$D0 + 1 picks the spread: up to 9, the word w at $01E626 + (9 -
 * n) * 2; up to $13, at (n - $0A) * 2; w / $128 (DIVU, the quotient)
 * spreads the chain across ($01E196) and w / $159 in depth ($01E1E6),
 * each from the first slot. Past $13 the chain's slots are freed
 * ($00570A) and (the code at $01E034, in $01DF60) state 2 (animation 0),
 * +$CE and +$D0 0. The pass reads no register it leaves.
 */
void sor2_kind2c_chain_up_state(uint32_t self) {
    if (sor2_hit_reaction(self) || sor2_hold_reaction(self)) return;
    const uint32_t part = slot_of(self);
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
    sor2_chain_spread_x(self, part, (uint16_t)(w / SPREAD_X));
    spread_y(self, part, (uint16_t)(w / SPREAD_Y));
}
