/*
 * Enemy kind $1A (table $0184D2; M2.2c, Stage 2 on): its hop state.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte; bit 0 */
    OBJ_ANIM_TIME = 0x16u, /* word */
    OBJ_FRAME = 0x18u,     /* word */
    OBJ_VISIBLE = 0x1Eu,   /* byte; bit 0: the animation ended */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_MOVE_X = 0x40u,    /* long */
    OBJ_Z = 0x5Eu,         /* long */
    OBJ_MOVE_CE = 0xCEu,   /* word */
    OBJ_COUNT_D0 = 0xD0u,  /* word */
    STATE_POUNCE = 0x20u,
    GRAVITY = 0x00004000u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | anim));
}

/*
 * @routine $018A54
 *
 * A state of kind $1A: the hit and hold reactions first ($00541A,
 * $00552C; taken: nothing more). At frame 3 (+$18) of its first tick
 * (+$16 = 1) it takes off: height +$5E 0, X speed +$2A $00020000
 * (negated facing right, +$0F bit 0 clear), Z speed +$2E $FFFA8000. At
 * frame 2 it flies: +$40 = +$2A, +$5E gains +$2E, which gains $4000;
 * landed (the height not negative) the speeds, +$40 and +$5E are cleared
 * and +$16 = 1; in the air, unless already in state $20, a player in
 * play ($00F234) within 7 in depth and $46 in X (unsigned) makes it
 * pounce: animation $38, state $20, sound $021F, and nothing more. Then,
 * whenever the animation has ended (+$1E bit 0): +$5E cleared, animation
 * 0, state 2, +$CE and +$D0 cleared. The dispatcher reads no register it
 * leaves.
 */
void sor2_kind1a_hop_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (frame == 2u) {
        sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
        const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
        sor2_w32(self + OBJ_SPEED_Z, vz + GRAVITY);
        const uint32_t z = sor2_r32(self + OBJ_Z) + vz;
        sor2_w32(self + OBJ_Z, z);
        if ((z & 0x80000000u) == 0u) {
            sor2_w32(self + OBJ_Z, 0u);
            sor2_w32(self + OBJ_MOVE_X, 0u);
            sor2_w32(self + OBJ_SPEED_X, 0u);
            sor2_w32(self + OBJ_SPEED_Z, 0u);
            sor2_w16(self + OBJ_ANIM_TIME, 0x0001u);
        } else if (sor2_r16(self + OBJ_STATE) != STATE_POUNCE) {
            const sor2_target_t t = sor2_pick_target(self);
            if (t.found && t.dy <= 0x0007u && t.dx <= 0x0046u) {
                set_anim(self, 0x0038u);
                sor2_w16(self + OBJ_STATE, STATE_POUNCE);
                sor2_sound_request(0x021Fu);
                return;
            }
        }
    } else if (sor2_r16(self + OBJ_ANIM_TIME) == 1u && frame == 3u) {
        sor2_w32(self + OBJ_Z, 0u);
        sor2_w32(self + OBJ_SPEED_X, 0x00020000u);
        sor2_w32(self + OBJ_SPEED_Z, 0xFFFA8000u);
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) sor2_w32(self + OBJ_SPEED_X, 0u - sor2_r32(self + OBJ_SPEED_X));
    }
    if ((sor2_r8(self + OBJ_VISIBLE) & 0x01u) == 0u) return;
    sor2_w32(self + OBJ_Z, 0u);
    set_anim(self, 0x0000u);
    sor2_w16(self + OBJ_STATE, 0x0002u);
    sor2_w16(self + OBJ_MOVE_CE, 0u);
    sor2_w16(self + OBJ_COUNT_D0, 0u);
}
