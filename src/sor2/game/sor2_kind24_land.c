/*
 * Enemy kind $24 (table $011DB0): the state that leaps and lands with a
 * shake of the screen (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_ANIM_16 = 0x16u,   /* word: the animation's step */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu,  /* bit 0: the animation's end */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Y = 0x2Eu,   /* long: the height's speed */
    OBJ_X_MOVE = 0x40u,    /* long: this frame's X move */
    OBJ_HEIGHT = 0x5Eu,    /* long; negative: above the ground */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    SHAKE = 0xFFFFFC4Cu,   /* byte: the screen shake's frames */
    GRAVITY = 0x4000u,
    SOUND_LAND = 0x0426u,
};

/*
 * @inside $012872. Stand again: +$CE cleared, the animation 0 (facing
 * kept), state 2; the code at $012872 that $0127EC and $0128E6 end in.
 */
static void stand(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * @routine $0128E6
 *
 * The hit and hold reactions first ($00541A, $00552C), which end the
 * frame when they start one. At the animation's end (bit 0 of +$1E) it
 * stands again ($012872). On frame 2 (+$18) it flies: the X move +$40 =
 * the X speed +$2A, the height speed +$2E gains $4000 and its old value
 * is added to the height +$5E (longs). Still above the ground (negative)
 * the frame ends; else the height, +$40, +$2A and +$2E are cleared,
 * +$16 = 1, the screen shakes ($FFFC4C = $1F) and sound $0426 is
 * requested (D1 = 0). The dispatcher reads no register it leaves.
 */
void sor2_kind24_land_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) {
        stand(self);
        return;
    }
    if (sor2_r16(self + OBJ_FRAME) != 2u) return;
    sor2_w32(self + OBJ_X_MOVE, sor2_r32(self + OBJ_SPEED_X));
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y);
    sor2_w32(self + OBJ_SPEED_Y, speed + GRAVITY);
    const uint32_t height = sor2_r32(self + OBJ_HEIGHT) + speed;
    sor2_w32(self + OBJ_HEIGHT, height);
    if ((height & 0x80000000u) != 0u) return;
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w32(self + OBJ_X_MOVE, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w16(self + OBJ_ANIM_16, 1u);
    sor2_w8(SHAKE, 0x1Fu);
    sor2_sound_request(SOUND_LAND);
}
