/*
 * Enemy kinds $16, $34 and $36 (M2.2c): handlers that the enemy
 * dispatcher ($00DD9E) reaches through their state table at $01A976.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_SHADOW_X = 0x20u,  /* long */
    OBJ_SPEED_2A = 0x2Au,  /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_FLAGS_49 = 0x49u,  /* bit 7 */
    OBJ_OFFSET_X = 0x5Au,  /* long */
    OBJ_OFFSET_Y = 0x5Eu,  /* long: the height above the shadow */
    OBJ_TIMER_72 = 0x72u,  /* word */
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/*
 * @routine $01BC86
 *
 * State $26 of the kinds at $01A976: the X offset +$5A moves into the
 * shadow X +$20 (+$5A cleared), the height +$5E is cleared, animation
 * $22, state $28, bit 7 of +$49 cleared and +$72 = $14. The dispatcher
 * reads no register it leaves.
 */
void sor2_kind16_land_offset(uint32_t self) {
    const uint32_t dx = sor2_r32(self + OBJ_OFFSET_X);
    sor2_w32(self + OBJ_OFFSET_X, 0u);
    sor2_w32(self + OBJ_SHADOW_X, sor2_r32(self + OBJ_SHADOW_X) + dx);
    sor2_w32(self + OBJ_OFFSET_Y, 0u);
    set_anim(self, 0x22u);
    sor2_w16(self + OBJ_STATE, 0x28u);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    sor2_w16(self + OBJ_TIMER_72, 0x14u);
}

/*
 * @routine $01BD34
 *
 * State $2C of the kinds at $01A976, a leap. The hit reaction first
 * ($00541A; taken: nothing more). The X speed +$40 = +$2A, the height
 * +$5E grows by +$2E, which grows by $6000. Landed (+$5E not negative):
 * +$5E, +$40, +$2A and +$2E cleared, state $2E, animation 6. In the air,
 * with a player in play ($00F234) within 7 in depth and $50 across: state
 * $30, animation $3E. The dispatcher reads no register it leaves.
 */
void sor2_kind16_leap(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, vz + 0x6000u);
    const uint32_t y = sor2_r32(self + OBJ_OFFSET_Y) + vz;
    sor2_w32(self + OBJ_OFFSET_Y, y);
    if ((int32_t)y >= 0) {
        sor2_w32(self + OBJ_OFFSET_Y, 0u);
        sor2_w32(self + OBJ_SPEED_X, 0u);
        sor2_w32(self + OBJ_SPEED_2A, 0u);
        sor2_w32(self + OBJ_SPEED_Z, 0u);
        sor2_w16(self + OBJ_STATE, 0x2Eu);
        set_anim(self, 0x06u);
        return;
    }
    const sor2_target_t t = sor2_pick_target(self);
    if (!t.found || t.dy > 7u || t.dx > 0x50u) return;
    set_anim(self, 0x3Eu);
    sor2_w16(self + OBJ_STATE, 0x30u);
}
