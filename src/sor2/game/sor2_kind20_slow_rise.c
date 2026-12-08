/*
 * Enemy kind $20 (M2.2c-coverage): state $22 of its table $0199C0, which
 * no recorded route runs.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_SPEED_Z = 0x2Eu,  /* long */
    OBJ_HEIGHT = 0x5Eu,   /* long: the height above the shadow */
    OBJ_MOVE = 0xCEu,     /* word */
    OBJ_MOVE_D0 = 0xD0u,  /* word */
    RISE_GRAVITY = 0x4000u,
};

/*
 * @routine $01A3FE
 *
 * State $22 of kind $20 (table $0199C0). The hit and hold reactions
 * first ($00541A, $00552C; taken: nothing more). Then +$2E is added to
 * the height +$5E and grows by $4000; once +$2E is not negative (the
 * original's BPL on the ADDI) it stands (the code at $01A2F8: animation
 * 0, state 2, +$CE and +$D0 cleared). The dispatcher reads no register
 * it leaves.
 */
void sor2_kind20_slow_rise_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + vz);
    const uint32_t next = vz + RISE_GRAVITY;
    sor2_w32(self + OBJ_SPEED_Z, next);
    if ((next & 0x80000000u) != 0u) return;
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0x01u));
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
}
