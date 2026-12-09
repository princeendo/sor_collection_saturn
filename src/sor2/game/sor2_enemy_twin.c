/*
 * Enemy kind $14 (table $01C110), which splits into a twin (+$C0 links
 * the two): its helpers at $01CB44 and on and some of its states
 * (M2.2c, Stage 2 on).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,  /* word */
    OBJ_ANIM = 0x0Eu,   /* word; bit 0: faces left */
    OBJ_FLAGS = 0x1Eu,  /* byte */
    OBJ_LINKED = 0x32u, /* byte; bit 0: +$34 holds a linked object */
    OBJ_LINK = 0x34u,   /* long: the linked object */
    OBJ_HIT = 0x49u,    /* byte; bit 4: hit by a player, bit 5 (on the player): hit something */
    OBJ_FREEZE = 0x50u, /* word */
    OBJ_HITTER = 0x8Au, /* long: the player that hit it */
    OBJECT_WORDS = 0x80u,
    STATE_TWIN = 0x44u,
    ANIM_TWIN = 0x3Eu,
    LEVEL = 0xFFFFFC6Au, /* word: twice the players' count */
    OBJ_06 = 0x06u,       /* long */
    OBJ_SPEED_2E = 0x2Eu, /* long */
    OBJ_HITTER_86 = 0x86u, /* long: the player it hit */
    OBJ_MOVE_CE = 0xCEu,  /* word */
    OBJ_COUNT_D0 = 0xD0u, /* word */
    OBJ_COUNT_D2 = 0xD2u, /* word */
    OBJ_FLAGS_DE = 0xDEu, /* byte */
    OBJ_WAIT_FD = 0xFDu,  /* byte: the least wait */
    ENEMY_LAST = 0xFFFFF100u, /* the last enemy object */
};

/*
 * @routine $01CB44
 *
 * Make `dst` (A0) a copy of `src` (A2): its 128 words, then on the copy
 * +$32 bit 0 cleared, state $44 and the animation +$0E = (+$0E & 1) |
 * $3E (the facing kept). A0 and A2 are as they came; its callers
 * ($01CA12, $01D060) read neither D0, D1 nor D2, which it changes.
 */
void sor2_twin_copy(uint32_t dst, uint32_t src) {
    for (unsigned i = 0; i < OBJECT_WORDS; i++) sor2_w16(dst + 2u * i, sor2_r16(src + 2u * i));
    sor2_w8(dst + OBJ_LINKED, (uint8_t)(sor2_r8(dst + OBJ_LINKED) & ~0x01u));
    sor2_w16(dst + OBJ_STATE, STATE_TWIN);
    sor2_w16(dst + OBJ_ANIM, (uint16_t)((sor2_r16(dst + OBJ_ANIM) & 0x0001u) | ANIM_TWIN));
}

/*
 * @routine $01CFD0
 *
 * When `self` (A2) has +$49 bit 4 (hit), clear it, clear bit 5 of +$49
 * on the player at +$8A and set the freeze +$50 to $3C. Its callers
 * ($01CB86, $01CCF4 and others) read neither A0 nor the flags it leaves.
 */
void sor2_twin_hit_freeze(uint32_t self) {
    const uint8_t hit = sor2_r8(self + OBJ_HIT);
    sor2_w8(self + OBJ_HIT, (uint8_t)(hit & ~0x10u));
    if ((hit & 0x10u) == 0u) return;
    const uint32_t hitter = sor2_r32(self + OBJ_HITTER);
    sor2_w8(hitter + OBJ_HIT, (uint8_t)(sor2_r8(hitter + OBJ_HIT) & ~0x20u));
    sor2_w16(self + OBJ_FREEZE, 0x003Cu);
}

/*
 * @routine $01D1D0
 *
 * Remove `self` (A2): when +$32 bit 0 is set (cleared here) the object
 * +$34 is freed too (state word, +$49 and +$1E cleared), then self.
 * Returns A0: that linked object when the bit was set, else `a0` (the
 * caller's A0) unchanged; $01D1F8 hands it on through an EXG.
 */
uint32_t sor2_twin_remove(uint32_t self, uint32_t a0) {
    const uint8_t linked = sor2_r8(self + OBJ_LINKED);
    sor2_w8(self + OBJ_LINKED, (uint8_t)(linked & ~0x01u));
    if ((linked & 0x01u) != 0u) {
        a0 = sor2_r32(self + OBJ_LINK);
        sor2_w16(a0 + OBJ_STATE, 0u);
        sor2_w8(a0 + OBJ_HIT, 0u);
        sor2_w8(a0 + OBJ_FLAGS, 0u);
    }
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_HIT, 0u);
    sor2_w8(self + OBJ_FLAGS, 0u);
    return a0;
}

/*
 * @routine $01D56E
 *
 * The attack of `self` (A2) against the players ($004FB2, with the
 * caller's D3.B `d3`) unless the word $FFFC6A is 0. Its callers
 * ($01CCF8, $01CD92 and others) read no register it leaves.
 */
void sor2_twin_hit_test(uint32_t self, uint8_t d3) {
    if (sor2_r16(LEVEL) != 0u) sor2_enemy_hit_test(self, d3);
}

/*
 * @routine $01D57E
 *
 * As $01D56E, but only when $FFFC6A is above 2 (an unsigned compare). Its
 * caller ($01CEEA) reads no register it leaves.
 */
void sor2_twin_hit_test_above2(uint32_t self, uint8_t d3) {
    if (sor2_r16(LEVEL) > 2u) sor2_enemy_hit_test(self, d3);
}

/* +$0E keeps its facing (bit 0) and takes `anim`. */
static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | anim));
}

/*
 * @routine $01D436
 *
 * A state of kind $14 (table $01C110): after the hit reaction ($00541A;
 * taken: nothing more), with A0 = +$86, it waits while +$49 bit 5 of
 * `self` (A2) and bit 4 of A0's +$49 are both set and the count +$D0,
 * decremented, is not 0. Otherwise: +$49 bit 7 set, bits 4 and 5
 * cleared, +$CE = $0B, +$D0 = a random number below +$FD ($00F686) plus
 * +$FD (a byte add), animation 0 and state 2. The dispatcher reads no
 * register it leaves.
 */
void sor2_twin_wait_hit(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    const uint32_t other = sor2_r32(self + OBJ_HITTER_86);
    if ((sor2_r8(self + OBJ_HIT) & 0x20u) != 0u && (sor2_r8(other + OBJ_HIT) & 0x10u) != 0u) {
        const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_COUNT_D0) - 1u);
        sor2_w16(self + OBJ_COUNT_D0, n);
        if (n != 0u) return;
    }
    sor2_w8(self + OBJ_HIT, (uint8_t)((sor2_r8(self + OBJ_HIT) | 0x80u) & ~0x30u));
    sor2_w16(self + OBJ_MOVE_CE, 0x000Bu);
    const uint8_t base = sor2_r8(self + OBJ_WAIT_FD);
    const uint16_t r = sor2_random_below8(base);
    sor2_w16(self + OBJ_COUNT_D0, (uint16_t)((r & 0xFF00u) | (uint8_t)(r + base)));
    set_anim(self, 0x0000u);
    sor2_w16(self + OBJ_STATE, 0x0002u);
}

/*
 * @routine $01D49A
 *
 * A state of kind $14 (table $01C110): when the enemy object $FFF100 is
 * free (state word 0), `self` (A2) stands: +$DE bit 0 cleared, +$49 bit 7
 * set, state 2 and animation 0. The dispatcher reads no register it
 * leaves.
 */
void sor2_twin_wait_last(uint32_t self) {
    if (sor2_r16(ENEMY_LAST) != 0u) return;
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
    sor2_w8(self + OBJ_HIT, (uint8_t)(sor2_r8(self + OBJ_HIT) | 0x80u));
    sor2_w16(self + OBJ_STATE, 0x0002u);
    set_anim(self, 0x0000u);
}

/*
 * @routine $01D276
 *
 * A state of kind $14 (table $01C110). While +$CE is 0 it waits for a
 * player ($00F234) within $60 in X (an unsigned compare), then sets +$CE
 * to 1 and +$D0 to 0. Each frame after that +$D0 counts down; when it
 * goes below 0 it is set to $32 and +$D2 is decremented: still 0 or more,
 * state $40, animation 6 and the long +$06 less $00100000; below 0, +$D0
 * = $1E, +$2E = $00010000, state $48 and animation 0. Every frame ends
 * with +$DE bit 4 set, so the enemy pass hands the D3.B it leaves to the
 * next handler: it returns it, what $00F234 leaves when it ran
 * (sor2_target_d3), else `d3`.
 */
uint8_t sor2_twin_rise(uint32_t self, uint8_t d3) {
    bool count = true;
    if (sor2_r16(self + OBJ_MOVE_CE) == 0u) {
        const sor2_target_t t = sor2_pick_target(self);
        d3 = sor2_target_d3(t);
        if (!t.found || t.dx > 0x0060u) {
            count = false;
        } else {
            sor2_w16(self + OBJ_MOVE_CE, (uint16_t)(sor2_r16(self + OBJ_MOVE_CE) + 1u));
            sor2_w16(self + OBJ_COUNT_D0, 0u);
        }
    }
    if (count) {
        const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_COUNT_D0) - 1u);
        sor2_w16(self + OBJ_COUNT_D0, n);
        if ((n & 0x8000u) != 0u) {
            sor2_w16(self + OBJ_COUNT_D0, 0x0032u);
            const uint16_t left = (uint16_t)(sor2_r16(self + OBJ_COUNT_D2) - 1u);
            sor2_w16(self + OBJ_COUNT_D2, left);
            if ((left & 0x8000u) == 0u) {
                sor2_w16(self + OBJ_STATE, 0x0040u);
                set_anim(self, 0x0006u);
                sor2_w32(self + OBJ_06, sor2_r32(self + OBJ_06) - 0x00100000u);
            } else {
                sor2_w16(self + OBJ_COUNT_D0, 0x001Eu);
                sor2_w32(self + OBJ_SPEED_2E, 0x00010000u);
                sor2_w16(self + OBJ_STATE, 0x0048u);
                set_anim(self, 0x0000u);
            }
        }
    }
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x10u));
    return d3;
}
