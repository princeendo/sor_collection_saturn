/*
 * Object state handlers (M2.2b): routines the object state dispatchers
 * ($00B47A, $00B516) call through their state tables with the object in
 * A2. Those callers then run $001B3C and set every register they use
 * again, so the handlers return nothing.
 */
#include "sor2_game.h"

enum {
    OBJ_STATE = 0x00u,     /* word: the state */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FLAGS_1E = 0x1Eu,  /* bit 0: may enter play */
    OBJ_X = 0x20u,         /* long: shadow X (the word is the pixel) */
    OBJ_FLAGS_49 = 0x49u,  /* bit 7: in play */
    OBJ_OFFSET_X = 0x5Au,  /* long: sprite X offset from the shadow */
    OBJ_OFFSET_Y = 0x5Eu,  /* long: sprite Y offset (height) */
    OBJ_TIMER_72 = 0x72u,  /* word */
    CAMERA_X = 0xFFFFFC22u, /* word: added to X for the screen X */
};

/*
 * @routine $010DB8
 *
 * Bring `self` (A2) down to its shadow: the X offset +$5A is added to X
 * (+$20, long) and cleared, the height +$5E cleared, and the animation
 * +$0E set to its facing bit | $16. When the screen X (X word + $FFFC22)
 * is then below -$20 or above $160 (signed words), the object leaves
 * play: state +$00 = $0A, bit 7 of +$49 cleared, +$72 = $3C.
 */
void sor2_drop_to_shadow(uint32_t self) {
    const uint32_t offset = sor2_r32(self + OBJ_OFFSET_X);
    sor2_w32(self + OBJ_OFFSET_X, 0u);
    sor2_w32(self + OBJ_X, sor2_r32(self + OBJ_X) + offset);
    sor2_w32(self + OBJ_OFFSET_Y, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | 0x16u));
    const int16_t screen_x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    if (screen_x >= -0x20 && screen_x <= 0x160) {
        return;
    }
    sor2_w16(self + OBJ_STATE, 0x0Au);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    sor2_w16(self + OBJ_TIMER_72, 0x3Cu);
}

/*
 * @routine $00C61E
 *
 * Wait to enter play: bit 7 of +$49 is cleared, and once bit 0 of +$1E is
 * set, `self` (A2) enters play instead: height +$5E = 0, bit 7 of +$49
 * set and bit 5 cleared, +$72 = 0, the animation +$0E keeps only its
 * facing bit, and the state +$00 becomes 2.
 */
void sor2_wait_to_enter(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) == 0u) {
        return;
    }
    sor2_w16(self + OBJ_OFFSET_Y, 0u);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)((sor2_r8(self + OBJ_FLAGS_49) | 0x80u) & ~0x20u));
    sor2_w16(self + OBJ_TIMER_72, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
}
