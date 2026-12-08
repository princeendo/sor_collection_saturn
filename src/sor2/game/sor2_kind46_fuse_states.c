/*
 * Item kind $46 (M2.2c-coverage): the states of its table $0109FA that no
 * recorded route runs. Kind $46 is the charge kind $14 throws ($01D34E,
 * state $0C) or holds ($01C566, state $0E); it goes off as $018C54's
 * object when +$4C runs out. Table $0109FA: states 2, 8, $0A $011C7A,
 * 4 $011CA6, 6 and $0C $011CF8, $0E $010C06, $10 $011C62.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM_END = 0x1Eu,  /* byte */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_FLAGS_32 = 0x32u,  /* byte: bit 0 linked to +$34, bit 1, bit 7 */
    OBJ_LINKED = 0x34u,    /* long: the object holding it */
    OBJ_MOVE_X = 0x40u,    /* long */
    OBJ_FLAGS_49 = 0x49u,  /* byte */
    OBJ_TIMER_4C = 0x4Cu,  /* word: the fuse; below 0 it goes off */
    OBJ_HEIGHT = 0x5Eu,    /* long: 0 on the ground, negative above it */
    FUSE_GRAVITY = 0x4000u,
    FUSE_RANGE = 0x00C8u,
    FUSE_BASE = 0x003Cu,
    STATE_COUNT = 0x0008u,
    STATE_PARTS = 0x0Au,
    STATE_PARTS_32 = 0x08u,
    PARTS_D3 = 3u,
};

/* $011D5C (the tail of $011CF8 that $011C7A and $011CA6 jump into): it
 * leaves play and goes off at its shadow ($018C54 with D0 0: state 8
 * with +$32 bit 1 set, else $0A; +$D2 3); state, +$49 and +$1E cleared. */
static void fuse_go_off(uint32_t self) {
    const uint16_t state = (sor2_r8(self + OBJ_FLAGS_32) & 0x02u) != 0u ? STATE_PARTS_32 : STATE_PARTS;
    sor2_spawn_parts(self, 0u, 0u, state, PARTS_D3);
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w8(self + OBJ_ANIM_END, 0u);
}

/*
 * @routine $011C7A
 *
 * Kind $46's states 2, 8 and $0A (table $0109FA): +$32 bit 1 cleared and
 * the fuse +$4C counts down. Not below 0: it moves by its speed
 * ($010F0C). Below 0: +$32 bit 0 cleared and, when it was set, also bit
 * 0 of the holder's (+$34) +$32; then it goes off ($011D5C). Its caller
 * $010AF0 reads no register it leaves.
 */
void sor2_kind46_fuse_count_state(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_32, (uint8_t)(sor2_r8(self + OBJ_FLAGS_32) & ~0x02u));
    const uint16_t timer = (uint16_t)(sor2_r16(self + OBJ_TIMER_4C) - 1u);
    sor2_w16(self + OBJ_TIMER_4C, timer);
    if ((timer & 0x8000u) == 0u) {
        (void)sor2_move_by_speed(self);
        return;
    }
    const uint8_t f32 = sor2_r8(self + OBJ_FLAGS_32);
    sor2_w8(self + OBJ_FLAGS_32, (uint8_t)(f32 & ~0x01u));
    if ((f32 & 0x01u) != 0u) {
        const uint32_t holder = sor2_r32(self + OBJ_LINKED);
        sor2_w8(holder + OBJ_FLAGS_32, (uint8_t)(sor2_r8(holder + OBJ_FLAGS_32) & ~0x01u));
    }
    fuse_go_off(self);
}

/*
 * @routine $011C62
 *
 * Kind $46's state $10 (table $0109FA): the fuse +$4C = a random number
 * below $C8 ($00F6A0) + $3C, state 8, then as state 8 ($011C7A, which it
 * falls into). Its caller $010AF0 reads no register it leaves.
 */
void sor2_kind46_fuse_light_state(uint32_t self) {
    sor2_w16(self + OBJ_TIMER_4C, (uint16_t)(sor2_random_below(FUSE_RANGE) + FUSE_BASE));
    sor2_w16(self + OBJ_STATE, STATE_COUNT);
    sor2_kind46_fuse_count_state(self);
}

/*
 * @routine $011CA6
 *
 * Kind $46's state 4 (table $0109FA), knocked loose ($011BA2): the fuse
 * +$4C counts down; below 0 it goes off ($011D5C). Else the X speed +$2A
 * is added to +$40 and it falls (+$2E added to the height +$5E, then
 * gravity $4000 on +$2E). On the ground (the height not negative) it
 * bounces: bit 7 of +$32 and of +$49 set, +$2E and +$2A halved (signed),
 * +$2E reversed and the height 0. Then $00EDDC moves it. Its caller
 * $010AF0 reads no register it leaves.
 */
void sor2_kind46_fuse_fall_state(uint32_t self) {
    const uint16_t timer = (uint16_t)(sor2_r16(self + OBJ_TIMER_4C) - 1u);
    sor2_w16(self + OBJ_TIMER_4C, timer);
    if ((timer & 0x8000u) != 0u) {
        fuse_go_off(self);
        return;
    }
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_MOVE_X) + sor2_r32(self + OBJ_SPEED_X));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, vz + FUSE_GRAVITY);
    const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + vz;
    sor2_w32(self + OBJ_HEIGHT, h);
    if ((h & 0x80000000u) == 0u) {
        sor2_w8(self + OBJ_FLAGS_32, (uint8_t)(sor2_r8(self + OBJ_FLAGS_32) | 0x80u));
        sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
        sor2_w32(self + OBJ_SPEED_Z, (uint32_t)((int32_t)sor2_r32(self + OBJ_SPEED_Z) >> 1));
        sor2_w32(self + OBJ_SPEED_X, (uint32_t)((int32_t)sor2_r32(self + OBJ_SPEED_X) >> 1));
        sor2_w32(self + OBJ_SPEED_Z, 0u - sor2_r32(self + OBJ_SPEED_Z));
        sor2_w32(self + OBJ_HEIGHT, 0u);
    }
    (void)sor2_move_in_area(self);
}
