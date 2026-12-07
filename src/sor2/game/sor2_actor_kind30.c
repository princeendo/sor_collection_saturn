/*
 * Enemy kind $1E (table $01907E; M2.2c, Stage 5 on): its hop.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_ANIM_TIME = 0x16u, /* word */
    OBJ_FRAME = 0x18u,     /* word */
    OBJ_VISIBLE = 0x1Eu,   /* byte; bit 0: the animation ended */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_MOVE_X = 0x40u,    /* long */
    OBJ_Z = 0x5Eu,         /* long */
    OBJ_MOVE_CE = 0xCEu,   /* word */
    OBJ_COUNT_D0 = 0xD0u,  /* word */
    GRAVITY = 0x00004000u,
};

/*
 * @routine $019972
 *
 * A state of kind $1E: the hit and hold reactions first ($00541A,
 * $00552C; taken: nothing more). When the animation has ended (+$1E bit
 * 0) `self` (A2) stands, at $0197DA: +$CE and +$D0 cleared, animation 0,
 * state 2. Else at frame 2 (+$18) it flies: +$40 = +$2A, the height +$5E
 * gains the Z speed +$2E, which gains $4000; landed (the height not
 * negative) the speeds, +$40 and +$5E are cleared and +$16 = 1. The
 * dispatcher reads no register it leaves.
 */
void sor2_kind30_hop(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_VISIBLE) & 0x01u) != 0u) {
        sor2_w16(self + OBJ_MOVE_CE, 0u);
        sor2_w16(self + OBJ_COUNT_D0, 0u);
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0x0001u));
        sor2_w16(self + OBJ_STATE, 0x0002u);
        return;
    }
    if (sor2_r16(self + OBJ_FRAME) != 2u) return;
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, vz + GRAVITY);
    const uint32_t z = sor2_r32(self + OBJ_Z) + vz;
    sor2_w32(self + OBJ_Z, z);
    if ((z & 0x80000000u) != 0u) return;
    sor2_w32(self + OBJ_Z, 0u);
    sor2_w32(self + OBJ_MOVE_X, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0u);
    sor2_w16(self + OBJ_ANIM_TIME, 0x0001u);
}
