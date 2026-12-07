/*
 * SoR2 native game logic: enemy kind $20 (table $0199C0), its eight-way
 * walk step, its hover height and lifting what it holds (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_X = 0x20u,         /* long: X in the stage, 16.16 */
    OBJ_Y = 0x24u,         /* long: depth, 16.16 */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_SPEED_Y = 0x44u,   /* long */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height offset, 0 or below (16.16) */
    OBJ_LIFT = 0xC0u,      /* long: the height's speed */
    OBJ_WAY = 0xD2u,       /* word: the way, 0-7 */
    OBJ_STUCK = 0xD4u,     /* word: 1 when a step did not move it */
    OBJ_SPEED = 0xD6u,     /* word: the walk speed (12.4 of a pixel) */
    OBJ_LOW = 0xFCu,       /* word: the lowest hover height, negated */
    OBJ_HIGH = 0xFEu,      /* word: the highest hover height, negated */
    WAY_SIGNS = 0x01A030u, /* by way: two bytes, the Y and X signs */
    WAY_ANIMS = 0x01A040u, /* words by way * 2 + facing */
    LIFT_STEP = 0x2000u,
    LIFT_DAMP = 0x1E85u,
    OBJ_STATE = 0x00u,      /* word */
    OBJ_LIFT_SPEED = 0x2Eu, /* long: the height's speed while lifting */
    OBJ_HOLDING = 0x86u,    /* long: the object held */
    LIFT_HELD_STEP = 0x8000u,
    STATE_LIFTED = 0x2Cu,
    ANIM_LIFTED = 0x22u,
};

static const int16_t LIFT_HELD_TOP = -370; /* $FE8E: the height word it rises to */

/* The speed for one sign byte: 0 none; else `speed`, negated when the
 * byte is -127 to -1 (the original's CMP.B from 0 then BMI). */
static uint32_t signed_speed(uint8_t sign, uint32_t speed) {
    if (sign == 0u) return 0u;
    return ((uint8_t)(0u - sign) & 0x80u) != 0u ? speed : 0u - speed;
}

/*
 * @routine $019FAE
 *
 * One walk step of `self` (A2) on its way +$D2 (& 7) at speed +$D6 (a
 * word, as 16.16 shifted down by 4, signed): the Y and X speeds +$44,
 * +$40 take the speed with the signs of the two bytes at $01A030 + way *
 * 2; the animation +$0E becomes the word at $01A040 + (way * 2 + facing)
 * * 2, keeping the facing bit. Then it moves in the walkable area
 * ($00EDDC); when neither X +$20 nor Y +$24 changed, +$D4 = 1. Its only
 * caller ($019E36, in kind $20's walk) calls $01A060 next and reads no
 * register it leaves.
 */
void sor2_kind32_walk_step(uint32_t self) {
    const uint16_t way2 = (uint16_t)((sor2_r16(self + OBJ_WAY) & 7u) * 2u);
    const uint32_t speed = (uint32_t)((int32_t)((uint32_t)sor2_r16(self + OBJ_SPEED) << 16) >> 4);
    const uint8_t *signs = sor2_data(WAY_SIGNS + way2, 2u);
    sor2_w32(self + OBJ_SPEED_Y, signed_speed(signs[0], speed));
    sor2_w32(self + OBJ_SPEED_X, signed_speed(signs[1], speed));
    const uint16_t facing = (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u);
    const uint16_t at = (uint16_t)((uint16_t)(way2 + facing) << 1);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_be16(sor2_data(WAY_ANIMS + at, 2u)) | facing));
    const uint32_t x = sor2_r32(self + OBJ_X);
    const uint32_t y = sor2_r32(self + OBJ_Y);
    (void)sor2_move_in_area(self);
    if (x == sor2_r32(self + OBJ_X) && y == sor2_r32(self + OBJ_Y)) sor2_w16(self + OBJ_STUCK, 1u);
}

/*
 * @routine $01A060
 *
 * The hover of `self` (A2): with the height word +$5E above -(+$FC)
 * (signed) the lift +$C0 goes down by $2000 (up); below -(+$FE) it goes
 * up by $2000; between them it is damped: less $1E85 when not negative,
 * plus $2000 when negative, and then, when at most $2000 (unsigned),
 * shifted left by 4 and negated. Then the height (a long) gains the lift
 * and is cleared unless it went negative. Its callers ($019D8A, $019E3A,
 * $01A78A) read no register it leaves.
 */
void sor2_kind32_hover(uint32_t self) {
    const int16_t h = (int16_t)sor2_r16(self + OBJ_HEIGHT);
    const int16_t low = (int16_t)(uint16_t)(0u - sor2_r16(self + OBJ_LOW));
    const int16_t high = (int16_t)(uint16_t)(0u - sor2_r16(self + OBJ_HIGH));
    uint32_t lift = sor2_r32(self + OBJ_LIFT);
    if (h > low) {
        lift -= LIFT_STEP;
    } else if (h < high) {
        lift += LIFT_STEP;
    } else {
        lift = (lift & 0x80000000u) != 0u ? lift + LIFT_STEP : lift - LIFT_DAMP;
        if (lift <= LIFT_STEP) lift = 0u - (lift << 4);
    }
    sor2_w32(self + OBJ_LIFT, lift);
    const uint32_t height = sor2_r32(self + OBJ_HEIGHT) + lift;
    sor2_w32(self + OBJ_HEIGHT, (height & 0x80000000u) != 0u ? height : 0u);
}

/*
 * @routine $01A624
 *
 * State $2A of kind $20 (table $0199C0): rising with the object it holds
 * (+$86). The height +$5E (a long) gains the speed +$2E, the held object
 * takes the same height, and the speed loses $8000. At $FE8E or above
 * (the height word, signed: -370) nothing more; else the speed is
 * cleared, animation $22 (keeping the facing bit), state $2C. The
 * dispatcher reads no register it leaves.
 */
void sor2_kind32_lift_held(uint32_t self) {
    const uint32_t held = sor2_r32(self + OBJ_HOLDING);
    const uint32_t speed = sor2_r32(self + OBJ_LIFT_SPEED);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + speed);
    sor2_w32(held + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT));
    sor2_w32(self + OBJ_LIFT_SPEED, sor2_r32(self + OBJ_LIFT_SPEED) - LIFT_HELD_STEP);
    if ((int16_t)sor2_r16(self + OBJ_HEIGHT) > LIFT_HELD_TOP) return;
    sor2_w32(self + OBJ_LIFT_SPEED, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | ANIM_LIFTED));
    sor2_w16(self + OBJ_STATE, STATE_LIFTED);
}
