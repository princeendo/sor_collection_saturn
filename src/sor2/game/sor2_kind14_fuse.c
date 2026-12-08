/*
 * SoR2 native game logic: a thrown charge of kind $14 (table $01C110)
 * and a bouncing item (table $01099A), each going off as $018C54's
 * object (M2.2c, Stage 2 on).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_ANIM_END = 0x1Eu,  /* byte */
    OBJ_SHADOW_X = 0x20u,  /* long */
    OBJ_SHADOW_Y = 0x24u,  /* long */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_FLAGS_32 = 0x32u,  /* byte */
    OBJ_MOVE_X = 0x40u,    /* long */
    OBJ_MOVE_Y = 0x44u,    /* long */
    OBJ_FLAGS_49 = 0x49u,  /* byte */
    OBJ_TIMER_4C = 0x4Cu,  /* word */
    OBJ_HEIGHT = 0x5Eu,    /* long: 0 on the ground, negative above it */
    OBJ_SPEED_Y = 0x78u,   /* long */
    OBJ_SLOW = 0xAAu,      /* long: taken from the X speed each frame */
    OBJ_STEP = 0xCEu,      /* word */
    OBJ_WAIT = 0xD0u,      /* word */
    FUSE_GRAVITY = 0x8000u,
    ITEM_GRAVITY = 0x4000u,
    ANIM_FUSE = 0x40u,
    ANIM_FUSE_LAST = 0x42u,
    WAIT_FUSE = 0x1Eu,
    WAIT_FUSE_LAST = 0x32u,
    SOUND_FUSE = 0x0219u,
    PARTS_FREE = 4u,
    STATE_PARTS = 0x0Au,
    STATE_PARTS_32 = 0x08u,
    PARTS_D3 = 3u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | anim));
}

/* $01D19E: with four effect slots free, it leaves play and goes off at
 * its shadow ($018C54: state $0A, +$D2 3). */
static void fuse_go_off(uint32_t self) {
    if (sor2_count_free_effects() < PARTS_FREE) return;
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w8(self + OBJ_ANIM_END, 0u);
    sor2_spawn_parts(self, sor2_r32(self + OBJ_SHADOW_X), sor2_r32(self + OBJ_SHADOW_Y), STATE_PARTS, PARTS_D3);
}

/*
 * @routine $01D0E8
 *
 * Kind $14's charge (table $01C110). Step +$CE 2: +$D0 counts down and
 * past 0 it goes off ($01D19E). Else, on the ground (+$5E 0) +$D0 counts
 * down; at 0 it lights (step 0: animation $40, +$D0 $1E, sound $0219)
 * or burns (step 1: animation $42, +$D0 $32), and the step counts up.
 * Then it moves: +$40 = its X speed +$2A, in the air with gravity
 * ($8000 on +$2E; landing, the height 0 and it goes off). On the ground
 * +$40 is negated facing right (+$0E bit 0 clear), the X speed slows by
 * +$AA (to 0, not below), it hits ($01D56E, with the dispatcher's
 * D3.B `d3`) and moves in the area ($00EDDC); clamped at an edge, it goes
 * off. The dispatcher reads no register it leaves.
 */
void sor2_kind14_fuse_state(uint32_t self, uint8_t d3) {
    if (sor2_r16(self + OBJ_STEP) == 2u) {
        const uint16_t wait = (uint16_t)(sor2_r16(self + OBJ_WAIT) - 1u);
        sor2_w16(self + OBJ_WAIT, wait);
        if ((wait & 0x8000u) != 0u) fuse_go_off(self);
        return;
    }
    if (sor2_r32(self + OBJ_HEIGHT) == 0u) {
        const uint16_t wait = (uint16_t)(sor2_r16(self + OBJ_WAIT) - 1u);
        sor2_w16(self + OBJ_WAIT, wait);
        if (wait == 0u) {
            if (sor2_r16(self + OBJ_STEP) != 0u) {
                set_anim(self, ANIM_FUSE_LAST);
                sor2_w16(self + OBJ_WAIT, WAIT_FUSE_LAST);
                sor2_w16(self + OBJ_STEP, (uint16_t)(sor2_r16(self + OBJ_STEP) + 1u));
            } else {
                set_anim(self, ANIM_FUSE);
                sor2_w16(self + OBJ_WAIT, WAIT_FUSE);
                sor2_w16(self + OBJ_STEP, (uint16_t)(sor2_r16(self + OBJ_STEP) + 1u));
                sor2_sound_request(SOUND_FUSE);
            }
        }
    }
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
    if (sor2_r32(self + OBJ_HEIGHT) != 0u) {
        const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
        sor2_w32(self + OBJ_SPEED_Z, vz + FUSE_GRAVITY);
        const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + vz;
        sor2_w32(self + OBJ_HEIGHT, h);
        if ((h & 0x80000000u) == 0u) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            fuse_go_off(self);
            return;
        }
    }
    if ((sor2_r8(self + OBJ_ANIM + 1u) & 1u) == 0u) sor2_w32(self + OBJ_MOVE_X, 0u - sor2_r32(self + OBJ_MOVE_X));
    const uint32_t vx = sor2_r32(self + OBJ_SPEED_X) - sor2_r32(self + OBJ_SLOW);
    sor2_w32(self + OBJ_SPEED_X, vx);
    if ((vx & 0x80000000u) != 0u) sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_twin_hit_test(self, d3);
    if (sor2_move_in_area(self).clamped != 0u) fuse_go_off(self);
}

/* $011D5C, the tail of $011CF8 that kind $46's states ($011C7A, $011CA6)
 * jump into: the item leaves play and goes off at its shadow ($018C54
 * with D0 0: state 8 with bit 1 of +$32 set, else $0A; +$D2 3); its
 * state, +$49 and +$1E cleared. */
void sor2_item_fuse_go_off(uint32_t self) {
    const uint16_t state = (sor2_r8(self + OBJ_FLAGS_32) & 0x02u) != 0u ? STATE_PARTS_32 : STATE_PARTS;
    sor2_spawn_parts(self, 0u, 0u, state, PARTS_D3);
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w8(self + OBJ_ANIM_END, 0u);
}

/*
 * @routine $011CF8
 *
 * An item bouncing until it goes off (table $01099A): +$4C counts down;
 * past 0 the item leaves play and goes off at its shadow ($018C54: state
 * 8 with bit 1 of +$32 set, else $0A; +$D2 3). Else it moves by its X and
 * Y speeds (+$2A, +$78 added to +$40, +$44) and falls (gravity $4000 on
 * +$2E); landing, it bounces: bit 7 of +$32 and +$49 set, its speeds
 * halved (signed), the Z speed reversed and the height 0. Then $00EDDC
 * moves it. Its caller $010AF0 reads no register.
 */
void sor2_item_bounce_fuse(uint32_t self) {
    const uint16_t timer = (uint16_t)(sor2_r16(self + OBJ_TIMER_4C) - 1u);
    sor2_w16(self + OBJ_TIMER_4C, timer);
    if ((timer & 0x8000u) != 0u) {
        sor2_item_fuse_go_off(self);
        return;
    }
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_MOVE_X) + sor2_r32(self + OBJ_SPEED_X));
    sor2_w32(self + OBJ_MOVE_Y, sor2_r32(self + OBJ_MOVE_Y) + sor2_r32(self + OBJ_SPEED_Y));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, vz + ITEM_GRAVITY);
    const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + vz;
    sor2_w32(self + OBJ_HEIGHT, h);
    if ((h & 0x80000000u) == 0u) {
        sor2_w8(self + OBJ_FLAGS_32, (uint8_t)(sor2_r8(self + OBJ_FLAGS_32) | 0x80u));
        sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
        sor2_w32(self + OBJ_SPEED_Z, (uint32_t)((int32_t)sor2_r32(self + OBJ_SPEED_Z) >> 1));
        sor2_w32(self + OBJ_SPEED_X, (uint32_t)((int32_t)sor2_r32(self + OBJ_SPEED_X) >> 1));
        sor2_w32(self + OBJ_SPEED_Y, (uint32_t)((int32_t)sor2_r32(self + OBJ_SPEED_Y) >> 1));
        sor2_w32(self + OBJ_SPEED_Z, 0u - sor2_r32(self + OBJ_SPEED_Z));
        sor2_w32(self + OBJ_HEIGHT, 0u);
    }
    (void)sor2_move_in_area(self);
}
