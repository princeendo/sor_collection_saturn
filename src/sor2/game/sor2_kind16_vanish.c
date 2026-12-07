/*
 * Kinds $16, $34 and $36 (state table $01A976, Stage 7 on): blinking out
 * (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_ANIM_DONE = 0x1Eu, /* byte; bit 4: hidden this frame */
    OBJ_FLAGS_49 = 0x49u, /* byte */
    OBJ_LEFT = 0x72u,     /* word: frames left */
    FRAME_COUNT = 0xFFFFFC11u, /* byte: bit 0 alternates each frame */
};

/*
 * @routine $01BCB6
 *
 * Blinking out: animation $22 (facing kept); +$72 counts down, and below
 * 0 the object leaves play (state 0, +$49 and +$1E cleared). Until then,
 * on frames with bit 0 of $FFFC11 clear, bit 4 of +$1E flips. The pass
 * reads no register it leaves.
 */
void sor2_kind16_blink_out(uint32_t self) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | 0x22u));
    const uint16_t left = (uint16_t)(sor2_r16(self + OBJ_LEFT) - 1u);
    sor2_w16(self + OBJ_LEFT, left);
    if ((left & 0x8000u) != 0u) {
        sor2_w16(self + OBJ_STATE, 0u);
        sor2_w8(self + OBJ_FLAGS_49, 0u);
        sor2_w8(self + OBJ_ANIM_DONE, 0u);
        return;
    }
    if ((sor2_r8(FRAME_COUNT) & 1u) == 0u) {
        sor2_w8(self + OBJ_ANIM_DONE, (uint8_t)(sor2_r8(self + OBJ_ANIM_DONE) ^ 0x10u));
    }
}
