/*
 * Kind $14 dropping to the ground (table $01C110, M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_SPEED_2A = 0x2Au, /* long */
    OBJ_SPEED_Z = 0x2Eu,  /* long */
    OBJ_SPEED_X = 0x40u,  /* long */
    OBJ_OFFSET_Y = 0x5Eu, /* long: the height above the shadow (negative: up) */
    OBJ_COUNT_D0 = 0xD0u, /* word */
    OBJ_COUNT_D2 = 0xD2u, /* word */
};

/*
 * @routine $01CEE0
 *
 * A state of kind $14 (table $01C110) for `self` (A2): after the hit
 * reaction ($00541A; taken: nothing more), the hit freeze ($01CFD0) and
 * the attack on the players from level 3 ($01D57E, with the dispatcher's
 * D3.B `d3`), the X speed +$40 = +$2A, the height +$5E grows by the Z
 * speed +$2E, which grows by $4000. Landed (+$5E not negative): +$5E and
 * +$2E cleared, +$D0 = 2, +$D2 = 0, state $3E and animation $30 with its
 * facing. The dispatcher reads no register it leaves.
 */
void sor2_kind14_drop_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    sor2_twin_hit_freeze(self);
    sor2_twin_hit_test_above2(self, d3);
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, vz + 0x4000u);
    const uint32_t y = sor2_r32(self + OBJ_OFFSET_Y) + vz;
    sor2_w32(self + OBJ_OFFSET_Y, y);
    if ((int32_t)y < 0) return;
    sor2_w32(self + OBJ_OFFSET_Y, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0u);
    sor2_w16(self + OBJ_COUNT_D0, 2u);
    sor2_w16(self + OBJ_COUNT_D2, 0u);
    sor2_w16(self + OBJ_STATE, 0x003Eu);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | 0x0030u));
}
