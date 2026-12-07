/*
 * Enemy kind $22 (the state table at $01751C), M2.2c: its states $1E
 * ($017F10) and $38 ($0183D8), and the leap aim $017F6A. The enemy pass
 * ($00DD8A) calls the state handlers through the table (JSR (A0)) with
 * the object in A2 and reads no register or flag they leave.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word: the animation; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 of the animation */
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 0, the animation has ended */
    OBJ_X = 0x20u,         /* long: X, 16.16 */
    OBJ_Y = 0x24u,         /* long: depth, 16.16 */
    OBJ_SPEED_KEEP = 0x2Au, /* long: the slide's speed, slowing */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_FLAGS_48 = 0x48u,  /* byte */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 7 can be grabbed, 6 */
    OBJ_SPEED_Y = 0xAAu,   /* long */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,   /* word: a count down */
    OBJ_MOVE_D2 = 0xD2u,   /* word: the fade's step */
    OBJ_FLAGS_DE = 0xDEu,  /* byte */
    CAMERA_X = 0xFFFFFC22u, /* long */
    CAMERA_Y = 0xFFFFFC26u, /* long */
    FADE_COLOURS = 0x01843Au, /* sixteen colours */
    SOUND_FADED = 0x0102u,
};

/*
 * @routine $017F10
 *
 * Kind $22, state $1E: a slide. +$49 bit 6 is cleared. While the
 * animation runs (+$1E bit 0 clear) the X speed +$40 is the slide speed
 * +$2A (negated when facing left, +$0F bit 0), which slows by $5000 a
 * frame to 0. At its end: the animation 0 with its facing, state 2, +$48
 * bit 0 cleared, +$CE = +$D0 = 0, +$2A = 0.
 */
void sor2_kind34_slide(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x40u));
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) != 0u) {
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
        sor2_w16(self + OBJ_STATE, 2u);
        sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) & ~0x01u));
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_MOVE_D0, 0u);
        sor2_w32(self + OBJ_SPEED_KEEP, 0u);
        return;
    }
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_KEEP);
    sor2_w32(self + OBJ_SPEED_X, speed);
    const uint32_t slower = speed - 0x5000u;
    sor2_w32(self + OBJ_SPEED_KEEP, (slower & 0x80000000u) != 0u ? 0u : slower);
    if ((sor2_r8(self + OBJ_FACING) & 1u) != 0u) {
        sor2_w32(self + OBJ_SPEED_X, (uint32_t)(0u - sor2_r32(self + OBJ_SPEED_X)));
    }
}

/* The 68000's DIVS.W #div then EXT.L: the quotient, sign-extended; on an
 * overflow (a quotient outside a signed word) the dividend's low word. */
static int32_t divs_ext(uint32_t n, int16_t div) {
    const int32_t q = (int32_t)n / div;
    if (q < -32768 || q > 32767) return (int16_t)(uint16_t)n;
    return (int16_t)q;
}

/*
 * @routine $017F6A
 *
 * Aim a leap of `self` (A2) at a random point on screen: X = -$FFFC22
 * (the long) + (random below $140) << 16, depth = $FFFC26 + $00A00000 +
 * (random below $40) << 16 ($00F6A0, X first); each less the object's
 * own (+$20, +$24, longs), divided by $500 (DIVS.W, the quotient kept
 * as a signed word) and shifted left by 5, gives the X speed +$2A and
 * the depth speed +$AA; the height speed +$2E is $FFFB0000. Its caller
 * $0179A4 (kind $22's leap) reads no register it leaves.
 */
void sor2_kind34_leap_aim(uint32_t self) {
    uint32_t x = (uint32_t)(0u - sor2_r32(CAMERA_X));
    x += (uint32_t)sor2_random_below(0x140u) << 16;
    uint32_t y = sor2_r32(CAMERA_Y) + 0x00A00000u;
    y += (uint32_t)sor2_random_below(0x40u) << 16;
    x -= sor2_r32(self + OBJ_X);
    y -= sor2_r32(self + OBJ_Y);
    sor2_w32(self + OBJ_SPEED_KEEP, (uint32_t)divs_ext(x, 0x500) << 5);
    sor2_w32(self + OBJ_SPEED_Y, (uint32_t)divs_ext(y, 0x500) << 5);
    sor2_w32(self + OBJ_SPEED_Z, 0xFFFB0000u);
}

/*
 * @routine $0183D8
 *
 * Kind $22, state $38: a palette fade. +$D0 counts down; below 0 it is
 * set to $0A and, while the step +$D2 is not 8, the sixteen colours at
 * $01843A are written at $20 in the palette buffer at level 7 - step
 * ($0018D0) and the step goes up. At step 8: +$CE, +$D2, +$D0 = 0, +$DE
 * bit 0 cleared, +$49 bit 7 set, sound $0102, then (the code at $018186
 * it jumps to) +$CE = +$D0 = 0, the animation 0 with its facing, state 2.
 */
void sor2_kind34_fade(uint32_t self) {
    const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, count);
    if ((count & 0x8000u) == 0u) return;
    sor2_w16(self + OBJ_MOVE_D0, 0x0Au);
    const uint16_t step = sor2_r16(self + OBJ_MOVE_D2);
    if (step != 8u) {
        sor2_fade_palette(FADE_COLOURS, 0x20u, (uint16_t)(7u - step), 0x0Fu);
        sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_r16(self + OBJ_MOVE_D2) + 1u));
        return;
    }
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D2, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    sor2_sound_request(SOUND_FADED);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
}
