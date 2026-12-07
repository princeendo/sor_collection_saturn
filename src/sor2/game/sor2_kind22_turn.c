/*
 * Enemy kind $16 (also kinds $34 and $36; the state table at $01A976),
 * M2.2c: its state $1E. The enemy pass ($00DD8A) calls it through the
 * table (JSR (A0)) with the object in A2 and reads no register or flag
 * it leaves.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word: the animation; bit 0: faces left */
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 0, the animation has ended */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 7 can be grabbed, 4 held, 5 holding */
    OBJ_COUNT_50 = 0x50u,  /* word */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* byte */
};

/*
 * @routine $01BA82
 *
 * Kind $16, state $1E: bit 7 of +$49 is cleared; when the animation has
 * ended (+$1E bit 0) the object turns round and stands again: +$50 =
 * $1E, +$DE bit 0 cleared, the facing (+$0E bit 0) flipped, +$49 bit 7
 * set and bits 4 and 5 cleared, +$CE = +$D0 = 0, the animation 0 with
 * the new facing, state 2.
 */
void sor2_kind22_turn(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) == 0u) return;
    sor2_w16(self + OBJ_COUNT_50, 0x1Eu);
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) ^ 1u));
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)((sor2_r8(self + OBJ_FLAGS_49) | 0x80u) & ~0x30u));
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
}
