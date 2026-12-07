/*
 * Enemy kind $32 (the state table at $01F626), M2.2c: its state $34.
 * The enemy pass ($00DD8A) calls it through the table (JSR (A0)) with
 * the object in A2 and reads no register or flag it leaves.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word: the animation; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 of the animation */
    OBJ_LOOP = 0x16u,      /* word */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 0, the animation has ended */
    OBJ_SPEED_KEEP = 0x2Au, /* long: the dash speed, slowing */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_SPEED_STEP = 0xAAu, /* long: added to +$2A each frame */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
};

/*
 * @routine $0204D0
 *
 * Kind $32, state $34: a dash. The hit and hold reactions first
 * ($00541A, $00552C; taken: nothing more). When the animation has ended
 * it stands again (the code at $01FF20): animation 0 with its facing,
 * state 2, +$CE = +$D0 = 0. On frame 2: X speed +$40 = +$2A, and +$2A +=
 * +$AA; when that goes negative, +$2A = 0, +$16 = 1 and +$40 grows by
 * $00200000; +$40 is negated facing right (+$0F bit 0 clear).
 */
void sor2_kind50_dash(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) != 0u) {
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
        sor2_w16(self + OBJ_STATE, 2u);
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_MOVE_D0, 0u);
        return;
    }
    if (sor2_r16(self + OBJ_FRAME) != 2u) return;
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_KEEP));
    const uint32_t v = sor2_r32(self + OBJ_SPEED_KEEP) + sor2_r32(self + OBJ_SPEED_STEP);
    sor2_w32(self + OBJ_SPEED_KEEP, v);
    if ((v & 0x80000000u) != 0u) {
        sor2_w32(self + OBJ_SPEED_KEEP, 0u);
        sor2_w16(self + OBJ_LOOP, 1u);
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) + 0x00200000u);
    }
    if ((sor2_r8(self + OBJ_FACING) & 1u) == 0u) {
        sor2_w32(self + OBJ_SPEED_X, (uint32_t)(0u - sor2_r32(self + OBJ_SPEED_X)));
    }
}
