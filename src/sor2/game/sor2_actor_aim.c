/*
 * SoR2 native game logic: an enemy's speed toward its target (M2.2b).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_ANIM = 0x0Eu,      /* word: animation; bit 0 the facing */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 set facing left */
    OBJ_X = 0x20u,         /* long: 16.16 X */
    OBJ_Y = 0x24u,         /* long: 16.16 Y */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Y = 0x2Eu,   /* long */
};

/*
 * @routine $00F618
 *
 * `self` (A2) faces way bit 0 of `dirs` (D1, from $00F234) and aims at a
 * point $C px in front of `target` (A0): behind it ($C - $18) when `self`
 * faces left (bit 0 of +$0F). The 16.16 X and Y distances, shifted right
 * 8, are doubled together until either one's size reaches $10000; with
 * X + Y zero X starts at $10000. Both go to the speeds +$2A and +$2E and
 * are returned as D0 (x) and D1 (y). Called by enemy kinds 8 and $0A's
 * state $22 ($014216 in $0141E2) to jump at a target past $78 across.
 */
sor2_pos_t sor2_aim_at(uint32_t self, uint32_t target, uint16_t dirs) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | (dirs & 1u)));
    uint32_t x = sor2_r32(target + OBJ_X) + 0x000C0000u;
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) x -= 0x00180000u;
    int32_t d0 = (int32_t)(x - sor2_r32(self + OBJ_X)) >> 8;
    int32_t d1 = (int32_t)(sor2_r32(target + OBJ_Y) - sor2_r32(self + OBJ_Y)) >> 8;
    if ((uint32_t)d0 + (uint32_t)d1 == 0u) d0 = 0x00010000;
    uint32_t ax = d0 < 0 ? 0u - (uint32_t)d0 : (uint32_t)d0;
    uint32_t ay = d1 < 0 ? 0u - (uint32_t)d1 : (uint32_t)d1;
    while (((ax | ay) & 0x00010000u) == 0u && (ax | ay) != 0u) {
        ax <<= 1;
        ay <<= 1;
        d0 = (int32_t)((uint32_t)d0 << 1);
        d1 = (int32_t)((uint32_t)d1 << 1);
    }
    sor2_w32(self + OBJ_SPEED_X, (uint32_t)d0);
    sor2_w32(self + OBJ_SPEED_Y, (uint32_t)d1);
    return (sor2_pos_t){(uint32_t)d0, (uint32_t)d1};
}
