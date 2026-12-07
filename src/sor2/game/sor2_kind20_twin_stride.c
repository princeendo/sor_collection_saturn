/*
 * Enemy kind $14's state $40 (table $01C110, Stage 2 on, M2.2c): a twin
 * striding along, which leaves play with its partner off screen.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_X = 0x20u,         /* word: the shadow X's whole part */
    OBJ_SPEED_2A = 0x2Au,  /* long */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_PARTNER = 0xC0u,   /* long: the twin */
    OBJ_COUNT = 0xD0u,     /* word: frames left in the stride's step */
    OBJ_STEP = 0xD2u,      /* word: the stride's step */
    SCROLL_X = 0xFFFFFC22u, /* word */
};

static void step(uint32_t self, uint16_t count, uint16_t anim) {
    sor2_w16(self + OBJ_COUNT, count);
    sor2_w16(self + OBJ_STEP, (uint16_t)(sor2_r16(self + OBJ_STEP) + 1u));
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | anim));
}

/*
 * @routine $01CF2E
 *
 * Kind $14's state $40. With $FFFC22 + +$20 (a word) below -$50 or above
 * $190 (signed), `self` (A2) and its partner +$C0 leave play ($01D1D0
 * each, the code at $01D1F8). Else: the hit reaction ($00541A; taken:
 * nothing more), the hit freeze ($01CFD0), the attack ($01D56E, with the
 * dispatcher's D3.B `d3`), +$40 = +$2A; and when +$D0 counts down to 0,
 * the next step by +$D2: 0 (and above 3): +$D0 = 5, animation $34; 1:
 * +$D0 = 2, animation $30; 2: +$D0 = 5, animation $32; each with +$D2 +
 * 1; 3: animation $30 alone. The enemy pass reads no register it leaves.
 */
void sor2_twin_stride(uint32_t self, uint8_t d3) {
    const int16_t x = (int16_t)(uint16_t)(sor2_r16(SCROLL_X) + sor2_r16(self + OBJ_X));
    if (x < -0x50 || x > 0x190) {
        const uint32_t a0 = sor2_twin_remove(self, 0u);
        (void)sor2_twin_remove(sor2_r32(self + OBJ_PARTNER), a0);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    sor2_twin_hit_freeze(self);
    sor2_twin_hit_test(self, d3);
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_COUNT) - 1u);
    sor2_w16(self + OBJ_COUNT, n);
    if (n != 0u) return;
    switch (sor2_r16(self + OBJ_STEP)) {
    case 1u: step(self, 0x0002u, 0x0030u); break;
    case 2u: step(self, 0x0005u, 0x0032u); break;
    case 3u: sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | 0x0030u)); break;
    default: step(self, 0x0005u, 0x0034u); break;
    }
}
