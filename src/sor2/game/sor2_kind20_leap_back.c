/*
 * SoR2 native game logic: enemy kind $20 (table $0199C0; M2.2c-coverage)
 * leaping back after it throws a player (state $30), and coming up from
 * below the floor (state $34). No recorded route runs either.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_0A = 0x0Au,        /* word: bit 15 */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0 (byte +$0F): faces left */
    OBJ_FACING = 0x0Fu,
    OBJ_FLAGS_1E = 0x1Eu,  /* bit 0: the animation's last frame was shown */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_MOVE_X = 0x40u,    /* long: this frame's X move */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 7 can be hit */
    OBJ_FREEZE = 0x4Au,    /* byte: frames to wait */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height, 16.16 */
    OBJ_LIFT = 0xC0u,      /* long */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_COUNT = 0xD0u,     /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* byte */
    GRAVITY = 0x3000u,
    SPEED_X_STEP = 0x4000u,
    RISE_TOP = -0x30,      /* the height word it stops rising at */
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/*
 * @routine $01A86E
 *
 * State $30 of kind $20 (table $0199C0), set by its grab ($01A798,
 * sor2_kind32_grab_state) when it throws the player: the hit and hold
 * reactions ($00541A, $00552C; taken: nothing more); while +$4A is not 0
 * it counts down and waits. Then the height +$5E takes the Z speed +$2E,
 * which loses $3000; this frame's X move +$40 is the X speed +$2A
 * (negated when it faces right, +$0F bit 0 clear), which gains $4000.
 * Until the animation's last frame (+$1E bit 0) it attacks the players
 * ($004FB2, `d3`: the dispatcher's D3.B); then +$C0 = +$2E and it stands
 * (the code at $01A2F8: animation 0, state 2, +$CE and +$D0 cleared).
 * The dispatcher reads no register it leaves.
 */
void sor2_kind20_leap_back_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint8_t freeze = sor2_r8(self + OBJ_FREEZE);
    if (freeze != 0u) {
        sor2_w8(self + OBJ_FREEZE, (uint8_t)(freeze - 1u));
        return;
    }
    const uint32_t speed_z = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + speed_z);
    sor2_w32(self + OBJ_SPEED_Z, speed_z - GRAVITY);
    const uint32_t speed_x = sor2_r32(self + OBJ_SPEED_X);
    sor2_w32(self + OBJ_MOVE_X, speed_x);
    sor2_w32(self + OBJ_SPEED_X, speed_x + SPEED_X_STEP);
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) sor2_w32(self + OBJ_MOVE_X, 0u - speed_x);
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) == 0u) {
        sor2_enemy_hit_test(self, d3);
        return;
    }
    sor2_w32(self + OBJ_LIFT, sor2_r32(self + OBJ_SPEED_Z));
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_COUNT, 0u);
}

/*
 * @routine $01A8CC
 *
 * State $34 of kind $20, set by its state 0 ($019A2C,
 * sor2_kind20_start_state) when +$CE's low byte is 2, which runs this the
 * same frame: the height +$5E takes the Z speed +$2E. While the height
 * word is above -$30 (signed) nothing more; then +$0A bit 15 is cleared,
 * state 2, animation 0, +$49 bit 7 set (it can be hit) and +$DE bit 0
 * cleared. Its callers read no register it leaves.
 */
void sor2_kind20_rise_from_below_state(uint32_t self) {
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + sor2_r32(self + OBJ_SPEED_Z));
    if ((int16_t)sor2_r16(self + OBJ_HEIGHT) > RISE_TOP) return;
    sor2_w16(self + OBJ_0A, (uint16_t)(sor2_r16(self + OBJ_0A) & 0x7FFFu));
    sor2_w16(self + OBJ_STATE, 2u);
    set_anim(self, 0x00u);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
}
