/*
 * Enemy kind $1E (the state table at $01907E), M2.2c: its state $22, a
 * leap that grabs a player. The enemy pass ($00DD8A) calls it through
 * the table (JSR (A0)) with the object in A2 and reads no register or
 * flag it leaves.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word: the animation; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 of the animation */
    OBJ_LOOP = 0x16u,      /* word: 1 once the leap has landed */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 0, the animation has ended */
    OBJ_SPEED_KEEP = 0x2Au, /* long: the leap's X speed */
    OBJ_SPEED_Z = 0x2Eu,   /* long: the height speed */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 7 can be grabbed, 4 held, 5 holding, 0 */
    OBJ_COUNT_4A = 0x4Au,  /* byte: frames to wait */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height (a word: nonzero, off the ground) */
    OBJ_HELD = 0x86u,      /* long: the object held */
    OBJ_HOLDER = 0x8Au,    /* long: the object holding */
    OBJ_SPEED_Y = 0xAAu,   /* long */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
    GRAB_REACH = 0x1Eu,    /* the farthest target, |dX| + |dY| */
};

/*
 * @routine $01968E
 *
 * Kind $1E, state $22: the hit and hold reactions first ($00541A,
 * $00552C; taken: nothing more); while +$4A is not 0 it counts down.
 * On frame 4 of the first loop (+$16 = 1) the leap starts: height 0, X
 * speed $40000, height speed $FFFA0000, depth speed $FFFFE000 (X and
 * depth negated facing right, +$0F bit 0 clear). On frame 3 it flies:
 * X speed +$40 = +$2A, +$2A += +$AA, the height +$5E += the height speed
 * +$2E, which grows by $8000; landing (the height not negative) stops it
 * (+$5E, +$40, +$2A, +$2E = 0, +$16 = 1). Then, while the animation runs,
 * its attack against the players ($004FB2, with the dispatcher's D3.B
 * `d3`). At its end, with a player in reach ($00F234: found, at most $1E
 * away) that can be grabbed (+$49 bit 7) and is not held, holding or off
 * the ground (+$49 bits 4, 5; +$5E word), it grabs it: the player's +$49
 * bit 0 is the facing, its bit 4 and this one's bit 5 set, +$86 / +$8A
 * linked both ways, the player in state $0C with animation $0C and the
 * facing opposite to this one's, +$D0 = $0F, +$CE = 0, and the hold
 * reaction ($00552C). Otherwise +$CE = +$D0 = 0, the animation 0 with
 * its facing, state 2.
 */
void sor2_kind30_grab(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint8_t wait = sor2_r8(self + OBJ_COUNT_4A);
    if (wait != 0u) {
        sor2_w8(self + OBJ_COUNT_4A, (uint8_t)(wait - 1u));
        return;
    }
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (frame == 3u) {
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_KEEP));
        sor2_w32(self + OBJ_SPEED_KEEP, sor2_r32(self + OBJ_SPEED_KEEP) + sor2_r32(self + OBJ_SPEED_Y));
        const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
        sor2_w32(self + OBJ_SPEED_Z, vz + 0x8000u);
        const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + vz;
        sor2_w32(self + OBJ_HEIGHT, h);
        if ((h & 0x80000000u) == 0u) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w32(self + OBJ_SPEED_X, 0u);
            sor2_w32(self + OBJ_SPEED_KEEP, 0u);
            sor2_w32(self + OBJ_SPEED_Z, 0u);
            sor2_w16(self + OBJ_LOOP, 1u);
        }
    } else if (sor2_r16(self + OBJ_LOOP) == 1u && frame == 4u) {
        sor2_w32(self + OBJ_HEIGHT, 0u);
        sor2_w32(self + OBJ_SPEED_KEEP, 0x00040000u);
        sor2_w32(self + OBJ_SPEED_Z, 0xFFFA0000u);
        sor2_w32(self + OBJ_SPEED_Y, 0xFFFFE000u);
        if ((sor2_r8(self + OBJ_FACING) & 1u) == 0u) {
            sor2_w32(self + OBJ_SPEED_KEEP, (uint32_t)(0u - sor2_r32(self + OBJ_SPEED_KEEP)));
            sor2_w32(self + OBJ_SPEED_Y, (uint32_t)(0u - sor2_r32(self + OBJ_SPEED_Y)));
        }
    }
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) == 0u) {
        sor2_enemy_hit_test(self, d3);
        return;
    }
    const sor2_target_t t = sor2_pick_target(self);
    const uint32_t p = t.target;
    if (t.found && t.dist <= GRAB_REACH && (sor2_r8(p + OBJ_FLAGS_49) & 0x80u) != 0u &&
        (sor2_r8(p + OBJ_FLAGS_49) & 0x30u) == 0u && sor2_r16(p + OBJ_HEIGHT) == 0u) {
        uint8_t f = (uint8_t)(sor2_r8(p + OBJ_FLAGS_49) & ~0x01u);
        if ((sor2_r8(self + OBJ_FACING) & 1u) == 0u) f |= 0x01u;
        sor2_w8(p + OBJ_FLAGS_49, f);
        sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x20u));
        sor2_w8(p + OBJ_FLAGS_49, (uint8_t)(sor2_r8(p + OBJ_FLAGS_49) | 0x10u));
        sor2_w32(self + OBJ_HELD, p);
        sor2_w32(self + OBJ_HOLDER, 0u);
        sor2_w32(p + OBJ_HOLDER, self);
        sor2_w32(p + OBJ_HELD, 0u);
        sor2_w16(p + OBJ_ANIM, (uint16_t)((sor2_r16(p + OBJ_ANIM) & 1u) | 0x0Cu));
        sor2_w16(p + OBJ_STATE, 0x0Cu);
        const uint16_t facing = (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) ^ 1u);
        sor2_w16(p + OBJ_ANIM, (uint16_t)((sor2_r16(p + OBJ_ANIM) & 0xFFFEu) | facing));
        sor2_w16(self + OBJ_MOVE_D0, 0x0Fu);
        sor2_w16(self + OBJ_MOVE, 0u);
        (void)sor2_hold_reaction(self);
        return;
    }
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
}
