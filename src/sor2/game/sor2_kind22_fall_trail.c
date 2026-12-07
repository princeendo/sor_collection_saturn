/*
 * SoR2 native game logic: enemy kind $16 (table $01A976, which kinds $34
 * and $36 share): a jump attack's fall, and an image trailing another
 * object (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_SLOT_CMD = 0x1Eu,  /* byte */
    OBJ_X = 0x20u,         /* word: X in the stage */
    OBJ_Y = 0x24u,         /* word: depth */
    OBJ_SPEED_2A = 0x2Au,  /* long: the jump's X speed */
    OBJ_SPEED_Z = 0x2Eu,   /* long: the fall speed */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_FLAGS_49 = 0x49u,  /* byte */
    OBJ_X_LAST = 0x4Cu,    /* word: X a frame back */
    OBJ_TIMER = 0x50u,     /* word: counts down (the enemy pass) */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height offset, 0 or below */
    OBJ_Y_PREV = 0x9Cu,    /* word: Y two frames back */
    OBJ_Y_LAST = 0xA4u,    /* word: Y a frame back */
    OBJ_LEADER = 0xAAu,    /* long: the object trailed */
    OBJ_X_PREV = 0xAEu,    /* word: X two frames back */
    GRAVITY = 0x6000u,
    STATE_LANDED = 0x2Eu,
    ANIM_LANDED = 0x06u,
};

/*
 * @routine $01BDBE
 *
 * State $30 of kind $16 (table $01A976): the fall of a jump attack. After
 * the hit reaction ($00541A; taken, nothing more) its attack hits the
 * players ($004FB2, with the dispatcher's D3.B `d3`), X speed +$40 takes
 * +$2A, and the height +$5E (a long) gains the fall speed +$2E, which
 * gains $6000. When the height is no longer negative it has landed: the
 * height and the speeds +$40, +$2A, +$2E cleared, state $2E, animation 6
 * (keeping the facing bit). The dispatcher reads no register it leaves.
 */
void sor2_kind22_jump_fall(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    sor2_enemy_hit_test(self, d3);
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));
    const uint32_t fall = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, fall + GRAVITY);
    const uint32_t height = sor2_r32(self + OBJ_HEIGHT) + fall;
    sor2_w32(self + OBJ_HEIGHT, height);
    if ((height & 0x80000000u) != 0u) return;
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_2A, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0u);
    sor2_w16(self + OBJ_STATE, STATE_LANDED);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | ANIM_LANDED));
}

/*
 * @routine $01BF84
 *
 * State $36 of kind $16 (table $01A976): an image that trails the object
 * at +$AA two frames behind. While the timer +$50 runs: X +$20 takes the
 * X of a frame back (+$4C), which takes that of two frames back (+$AE),
 * which takes the leader's X; Y +$24, +$A4 and +$9C the same with the
 * leader's Y; the facing bit of the animation is the leader's. When the
 * timer is 0 it leaves play: state, +$49 and +$1E cleared. The
 * dispatcher reads no register it leaves.
 */
void sor2_kind22_trail(uint32_t self) {
    if (sor2_r16(self + OBJ_TIMER) == 0u) {
        sor2_w16(self + OBJ_STATE, 0u);
        sor2_w8(self + OBJ_FLAGS_49, 0u);
        sor2_w8(self + OBJ_SLOT_CMD, 0u);
        return;
    }
    const uint32_t leader = sor2_r32(self + OBJ_LEADER);
    sor2_w16(self + OBJ_X, sor2_r16(self + OBJ_X_LAST));
    sor2_w16(self + OBJ_X_LAST, sor2_r16(self + OBJ_X_PREV));
    sor2_w16(self + OBJ_X_PREV, sor2_r16(leader + OBJ_X));
    sor2_w16(self + OBJ_Y, sor2_r16(self + OBJ_Y_LAST));
    sor2_w16(self + OBJ_Y_LAST, sor2_r16(self + OBJ_Y_PREV));
    sor2_w16(self + OBJ_Y_PREV, sor2_r16(leader + OBJ_Y));
    const uint16_t facing = (uint16_t)(sor2_r16(leader + OBJ_ANIM) & 1u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | facing));
}
