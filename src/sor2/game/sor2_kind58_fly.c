/*
 * SoR2 native game logic: enemy kind $3A (table $0207F2; M2.2c, Stage 3)
 * flying along its chain: hit, flying back, and going off.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_LINK = 0x10u,      /* word */
    OBJ_ANIM_END = 0x1Eu,  /* byte: bit 4 */
    OBJ_SHADOW_X = 0x20u,  /* long */
    OBJ_SHADOW_Y = 0x24u,  /* long */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_FLAGS_48 = 0x48u,  /* byte */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 0 faces left, bit 7 */
    OBJ_HIT_4A = 0x4Au,    /* byte */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_LIFE = 0x80u,      /* word */
    OBJ_LIVES = 0x82u,     /* word: extra bars of life */
    OBJ_DAMAGE = 0x8Eu,    /* word: the hit's damage */
    OBJ_BAR_90 = 0x90u,    /* word */
    OBJ_SPEED_Y = 0xAAu,   /* long */
    OBJ_WAIT = 0xD0u,      /* word */
    LIFE_BAR = 0x68u,
    STATE_START = 0x02u,
    STATE_KNOCKED = 0x06u,
    STATE_FLY_BACK = 0x16u,
    ANIM_START = 0x30u,
    SOUND_HIT = 0x0452u,
    PARTS_X = 0x05600000u,
    PARTS_Y = 0x00500000u,
    PARTS_STATE = 0x08u,
    PARTS_D3 = 0x09u,
};

/*
 * @routine $0209E0
 *
 * One step of kind $3A's flight: +$D0 counts down and, past 0, a new aim
 * ($020A08). Then it moves by its speeds (+$2A, +$AA, +$2E added to
 * +$20, +$24, +$5E) and its chain follows ($0208C4). Its callers
 * ($0209DA, $020ACC and the other kind $3A states) read no register it
 * leaves.
 */
void sor2_kind58_fly_step(uint32_t self) {
    const uint16_t wait = (uint16_t)(sor2_r16(self + OBJ_WAIT) - 1u);
    sor2_w16(self + OBJ_WAIT, wait);
    if ((wait & 0x8000u) != 0u) sor2_kind58_aim_throw(self);
    sor2_w32(self + OBJ_SHADOW_X, sor2_r32(self + OBJ_SHADOW_X) + sor2_r32(self + OBJ_SPEED_X));
    sor2_w32(self + OBJ_SHADOW_Y, sor2_r32(self + OBJ_SHADOW_Y) + sor2_r32(self + OBJ_SPEED_Y));
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + sor2_r32(self + OBJ_SPEED_Z));
    sor2_kind58_place_links(self);
}

/*
 * @routine $020A7A
 *
 * Kind $3A hit (+$4A cleared). The damage +$8E comes off the life +$80;
 * while some is left (or no damage) it is pushed back: X speed 5, the
 * others 0, +$D0 $14, a step ($0209E0), state $16, bit 7 of +$49
 * cleared. Out of life with a bar left (+$82), the bar is used: +$80
 * gains $68, +$90 = $0C, and it is pushed back as before. Out of life
 * and bars, it is knocked away: X speed 6, Y 0, Z -2, +$D0 $3C, +$49
 * cleared, state 6, a step, sound $0452. Facing left (+$49 bit 0), the
 * X speed is negated after the step. The dispatcher reads no register it
 * leaves.
 */
void sor2_kind58_hit_state(uint32_t self) {
    sor2_w8(self + OBJ_HIT_4A, 0u);
    const uint16_t damage = sor2_r16(self + OBJ_DAMAGE);
    bool push = true;
    if (damage != 0u) {
        const uint16_t life = sor2_r16(self + OBJ_LIFE);
        sor2_w16(self + OBJ_LIFE, (uint16_t)(life - damage));
        if (life <= damage) {
            if (sor2_r16(self + OBJ_LIVES) != 0u) {
                sor2_w16(self + OBJ_LIVES, (uint16_t)(sor2_r16(self + OBJ_LIVES) - 1u));
                sor2_w16(self + OBJ_LIFE, (uint16_t)(sor2_r16(self + OBJ_LIFE) + LIFE_BAR));
                sor2_w16(self + OBJ_BAR_90, 0x000Cu);
            } else {
                push = false;
            }
        }
    }
    if (push) {
        sor2_w32(self + OBJ_SPEED_X, 0x00050000u);
        sor2_w32(self + OBJ_SPEED_Y, 0u);
        sor2_w32(self + OBJ_SPEED_Z, 0u);
        sor2_w16(self + OBJ_WAIT, 0x0014u);
        sor2_kind58_fly_step(self);
        sor2_w16(self + OBJ_STATE, STATE_FLY_BACK);
        sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    } else {
        sor2_w32(self + OBJ_SPEED_X, 0x00060000u);
        sor2_w32(self + OBJ_SPEED_Y, 0u);
        sor2_w32(self + OBJ_SPEED_Z, 0xFFFE0000u);
        sor2_w16(self + OBJ_WAIT, 0x003Cu);
        sor2_w8(self + OBJ_FLAGS_49, 0u);
        sor2_w16(self + OBJ_STATE, STATE_KNOCKED);
        sor2_kind58_fly_step(self);
        sor2_sound_request(SOUND_HIT);
    }
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x01u) != 0u)
        sor2_w32(self + OBJ_SPEED_X, 0u - sor2_r32(self + OBJ_SPEED_X));
}

/*
 * @routine $020B16
 *
 * Kind $3A state $16, pushed back: while +$D0 is not 0, a step ($0209E0)
 * and bit 4 of +$1E flipped (it blinks); then bit 7 of +$49 and bit 4 of +$1E set,
 * state 2, animation $30 (the facing kept) and a step. The dispatcher
 * reads no register it leaves.
 */
void sor2_kind58_fly_back_state(uint32_t self) {
    if (sor2_r16(self + OBJ_WAIT) != 0u) {
        sor2_kind58_fly_step(self);
        sor2_w8(self + OBJ_ANIM_END, (uint8_t)(sor2_r8(self + OBJ_ANIM_END) ^ 0x10u));
        return;
    }
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    sor2_w8(self + OBJ_ANIM_END, (uint8_t)(sor2_r8(self + OBJ_ANIM_END) | 0x10u));
    sor2_w16(self + OBJ_STATE, STATE_START);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | ANIM_START));
    sor2_kind58_fly_step(self);
}

/*
 * @routine $020B94
 *
 * Kind $3A state 6, knocked away: while +$D0 is not 0, a step ($0209E0);
 * then its chain is freed ($00570A), it leaves play (state, +$49, +$1E
 * cleared) and goes off at ($0560, $0050) ($018C54: state 8, +$D2 9),
 * with sound $0452. The dispatcher reads no register it leaves.
 */
void sor2_kind58_knocked_state(uint32_t self) {
    if (sor2_r16(self + OBJ_WAIT) != 0u) {
        sor2_kind58_fly_step(self);
        return;
    }
    sor2_free_slot_chain(self);
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w8(self + OBJ_ANIM_END, 0u);
    sor2_spawn_parts(self, PARTS_X, PARTS_Y, PARTS_STATE, PARTS_D3);
    sor2_sound_request(SOUND_HIT);
}
