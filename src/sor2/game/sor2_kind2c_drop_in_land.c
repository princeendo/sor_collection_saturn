/*
 * Enemy kind $2C (M2.2c-coverage): state $28 of its table $01D58E, the
 * drop in from above, which no recorded route runs.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_ANIM_TICK = 0x16u, /* word */
    OBJ_FRAME = 0x18u,     /* word */
    OBJ_ANIM_END = 0x1Eu,  /* byte: bit 0, the animation ended */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_MOVE_X = 0x40u,    /* long */
    OBJ_HEIGHT = 0x5Eu,    /* long: 0 on the ground, negative above it */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
    SHAKE = 0xFFFFFC4Cu,   /* byte: the screen shake */
    DROP_FRAME = 6u,
    DROP_GRAVITY = 0x6000u,
    SHAKE_LAND = 0x1Fu,
    SOUND_LAND = 0x0426u,
};

/*
 * @routine $01E5C4
 *
 * State $28 of kind $2C (table $01D58E), dropping in ($01E59C sets it).
 * The hit and hold reactions first ($00541A, $00552C; taken: nothing
 * more). At the animation's end (+$1E bit 0) it stands (the code at
 * $01E034: animation 0, state 2, +$CE and +$D0 cleared). Else only at
 * frame 6 (+$18): +$40 = +$2A, and it falls: +$2E added to the height
 * +$5E, then $6000 to +$2E. Still above the ground (the height negative)
 * nothing more; else the height, +$40, +$2A and +$2E are cleared, +$16 =
 * 1, the screen shakes ($FFFC4C = $1F) and sound $0426. The dispatcher
 * reads no register it leaves.
 */
void sor2_kind2c_drop_in_land_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_ANIM_END) & 0x01u) != 0u) {
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0x01u));
        sor2_w16(self + OBJ_STATE, 2u);
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_MOVE_D0, 0u);
        return;
    }
    if (sor2_r16(self + OBJ_FRAME) != DROP_FRAME) return;
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, vz + DROP_GRAVITY);
    const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + vz;
    sor2_w32(self + OBJ_HEIGHT, h);
    if ((h & 0x80000000u) != 0u) return;
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w32(self + OBJ_MOVE_X, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0u);
    sor2_w16(self + OBJ_ANIM_TICK, 1u);
    sor2_w8(SHAKE, SHAKE_LAND);
    sor2_sound_request(SOUND_LAND);
}
