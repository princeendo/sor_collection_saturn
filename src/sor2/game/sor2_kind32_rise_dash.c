/*
 * Enemy kind $20 (the state table at $0199C0), M2.2c: its state $20.
 * The enemy pass ($00DD8A) calls it through the table (JSR (A0)) with
 * the object in A2 and reads no register or flag it leaves.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word: the animation; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 of the animation */
    OBJ_SPEED_KEEP = 0x2Au, /* long: the X speed, growing */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_COUNT_4A = 0x4Au,  /* byte: frames to wait */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_MOVE_D0 = 0xD0u,   /* word: frames left */
};

/*
 * @routine $01A4A8
 *
 * Kind $20, state $20: a rising dash. The hit and hold reactions first
 * ($00541A, $00552C; taken: nothing more); while +$4A is not 0 it counts
 * down. Then the height +$5E rises by $2000, the X speed +$40 is +$2A
 * (negated facing right, +$0F bit 0 clear), which grows by $4000, and
 * its attack against the players ($004FB2, with the dispatcher's D3.B
 * `d3`). When +$D0 counts down to 0, or the object is off screen in X
 * ($01A94C), it stands again (the code at $01A2F8): the animation 0 with
 * its facing, state 2, +$CE = +$D0 = 0.
 */
void sor2_kind32_rise(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint8_t wait = sor2_r8(self + OBJ_COUNT_4A);
    if (wait != 0u) {
        sor2_w8(self + OBJ_COUNT_4A, (uint8_t)(wait - 1u));
        return;
    }
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + 0xFFFFE000u);
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_KEEP));
    sor2_w32(self + OBJ_SPEED_KEEP, sor2_r32(self + OBJ_SPEED_KEEP) + 0x4000u);
    if ((sor2_r8(self + OBJ_FACING) & 1u) == 0u) {
        sor2_w32(self + OBJ_SPEED_X, (uint32_t)(0u - sor2_r32(self + OBJ_SPEED_X)));
    }
    sor2_enemy_hit_test(self, d3);
    const uint16_t left = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, left);
    if (left != 0u && !sor2_off_screen_x(self)) return;
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
}
