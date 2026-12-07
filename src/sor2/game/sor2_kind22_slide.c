/*
 * Kind $22 enemies (state table $01751C, Stage 3 on): the slide and the
 * wait after it, getting up (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left (the low byte is +$0F) */
    OBJ_ANIM_LO = 0x0Fu,  /* byte */
    OBJ_FRAME = 0x18u,    /* word: the animation frame */
    OBJ_ANIM_DONE = 0x1Eu, /* byte; bit 0: the animation has ended */
    OBJ_SLIDE = 0x2Au,    /* long: the slide speed */
    OBJ_SLIDE_DROP = 0x2Eu, /* long: taken off the slide speed each frame */
    OBJ_SPEED_X = 0x40u,  /* long */
    OBJ_FLAGS_49 = 0x49u, /* byte */
    OBJ_WAIT_4A = 0x4Au,  /* byte: frames to wait */
    OBJ_CE = 0xCEu,       /* word */
    OBJ_D0 = 0xD0u,       /* word */
    OBJ_FLAGS_DE = 0xDEu, /* byte */
};

/* The animation keeps its facing and becomes `bits`. */
static void set_anim(uint32_t self, uint16_t bits) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | bits));
}

/* $018186, the end both slides share: +$CE and +$D0 cleared, the
 * animation 0 (facing kept), state 2. */
static void back_to_state2(uint32_t self) {
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_D0, 0u);
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * @routine $0183A4
 *
 * Kind $22's wait for its animation: when it ends (bit 0 of +$1E) the
 * animation becomes 0 (facing kept), state $38 and +$D0 = $3C. The pass
 * reads no register it leaves.
 */
void sor2_kind22_wait_anim(uint32_t self) {
    if (!(sor2_r8(self + OBJ_ANIM_DONE) & 1u)) return;
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 0x38u);
    sor2_w16(self + OBJ_D0, 0x3Cu);
}

/*
 * @routine $018116
 *
 * Kind $22 after a move: a hit ($00541A) or a hold ($00552C) takes over;
 * otherwise, when the animation has ended (bit 0 of +$1E), back to state
 * 2 ($018186). The pass reads no register it leaves.
 */
void sor2_kind22_recover_18116(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_ANIM_DONE) & 1u) != 0u) back_to_state2(self);
}

/*
 * @routine $01812E
 *
 * Kind $22's slide: a hold ($00552C) or a hit ($00541A) takes over (in
 * that order). While +$4A is nonzero it counts down and nothing else
 * happens. When the animation has ended (bit 0 of +$1E): back to state 2
 * ($018186). On frame 2 the slide runs: +$40 = +$2A, then +$2A -= +$2E;
 * a negative result stops it (+$40, +$2A and +$2E cleared, back to state
 * 2); otherwise +$40 is negated when facing right (bit 0 of +$0F clear)
 * and the hit test $004FB2 runs with the pass's D3.B (`d3`). The pass
 * reads no register it leaves.
 */
void sor2_kind22_slide(uint32_t self, uint8_t d3) {
    if (sor2_hold_reaction(self)) return;
    if (sor2_hit_reaction(self)) return;
    const uint8_t wait = sor2_r8(self + OBJ_WAIT_4A);
    if (wait != 0u) {
        sor2_w8(self + OBJ_WAIT_4A, (uint8_t)(wait - 1u));
        return;
    }
    if ((sor2_r8(self + OBJ_ANIM_DONE) & 1u) != 0u) {
        back_to_state2(self);
        return;
    }
    if (sor2_r16(self + OBJ_FRAME) != 2u) return;
    const uint32_t slide = sor2_r32(self + OBJ_SLIDE);
    sor2_w32(self + OBJ_SPEED_X, slide);
    const uint32_t left = slide - sor2_r32(self + OBJ_SLIDE_DROP);
    sor2_w32(self + OBJ_SLIDE, left);
    if ((left & 0x80000000u) != 0u) {
        sor2_w32(self + OBJ_SPEED_X, 0u);
        sor2_w32(self + OBJ_SLIDE, 0u);
        sor2_w32(self + OBJ_SLIDE_DROP, 0u);
        back_to_state2(self);
        return;
    }
    if ((sor2_r8(self + OBJ_ANIM_LO) & 1u) == 0u) sor2_w32(self + OBJ_SPEED_X, 0u - slide);
    sor2_enemy_hit_test(self, d3);
}

/*
 * @routine $017E30
 *
 * Kind $22 getting up: bit 7 of +$49 cleared; when the animation has
 * ended (bit 0 of +$1E): bit 0 of +$DE cleared, it turns round (bit 0 of
 * +$0E flipped), bit 7 of +$49 set and bits 4 and 5 cleared, +$CE and
 * +$D0 cleared, animation 0 and state 2. The pass reads no register it
 * leaves.
 */
void sor2_kind22_get_up(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    if ((sor2_r8(self + OBJ_ANIM_DONE) & 1u) == 0u) return;
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) ^ 1u));
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)((sor2_r8(self + OBJ_FLAGS_49) | 0x80u) & ~0x30u));
    back_to_state2(self);
}
