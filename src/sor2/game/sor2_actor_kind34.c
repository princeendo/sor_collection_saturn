/*
 * Enemy kind $22 (table $01751C; M2.2c, Stage 3 on): its fall.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_SPEED_X = 0x2Au,  /* long */
    OBJ_SPEED_Z = 0x2Eu,  /* long */
    OBJ_MOVE_X = 0x40u,   /* long */
    OBJ_MOVE_Y = 0x44u,   /* long */
    OBJ_Z = 0x5Eu,        /* long */
    OBJ_SPEED_Y = 0xAAu,  /* long */
    GRAVITY = 0x00004000u,
};

/*
 * @routine $018364
 *
 * A state of kind $22, in the air: `self` (A2) moves by +$2A in X (+$40)
 * and +$AA in depth (+$44); the height +$5E gains the Z speed +$2E,
 * which gains $4000. Landed (the height not negative): +$5E, +$40 and
 * +$44 cleared, animation $1A, state $36. The dispatcher reads no
 * register it leaves.
 */
void sor2_kind34_fall(uint32_t self) {
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
    sor2_w32(self + OBJ_MOVE_Y, sor2_r32(self + OBJ_SPEED_Y));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, vz + GRAVITY);
    const uint32_t z = sor2_r32(self + OBJ_Z) + vz;
    sor2_w32(self + OBJ_Z, z);
    if ((z & 0x80000000u) != 0u) return;
    sor2_w32(self + OBJ_Z, 0u);
    sor2_w32(self + OBJ_MOVE_X, 0u);
    sor2_w32(self + OBJ_MOVE_Y, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | 0x001Au));
    sor2_w16(self + OBJ_STATE, 0x0036u);
}
