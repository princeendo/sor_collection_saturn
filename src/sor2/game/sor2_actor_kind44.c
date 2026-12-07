/*
 * Enemy kind $2C (table $01D58E; M2.2c, Stage 7 on): its screen test,
 * the shot it fires and the bounce it starts.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_X = 0x02u,        /* long: a slot's X */
    OBJ_Y = 0x06u,        /* long: a slot's Y */
    OBJ_TILE = 0x0Au,     /* word */
    OBJ_KIND = 0x0Cu,     /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,   /* byte; bit 0 */
    OBJ_LINK = 0x10u,     /* word: $FFFF for none */
    OBJ_VISIBLE = 0x1Eu,  /* byte */
    OBJ_SLOT = 0x1Fu,     /* byte: the next slot's index */
    OBJ_SHADOW_X = 0x20u, /* long; its high word the X */
    OBJ_SHADOW_Y = 0x24u, /* long */
    OBJ_SPEED_X = 0x2Au,  /* long */
    OBJ_SPEED_Z = 0x2Eu,  /* long */
    OBJ_JUMP_C4 = 0xC4u,  /* long */
    OBJ_MOVE_CE = 0xCEu,  /* word */
    OBJ_WAY_D2 = 0xD2u,   /* word: the way, 0-7 (low three bits) */
    OBJ_SPEED_D6 = 0xD6u, /* word: the speed */
    CAMERA_X = 0xFFFFFC22u, /* word */
    SLOTS = 0xFFFFFA00u,  /* the sprite slots, 32 bytes each */
    WAYS = 0x01DD04u,     /* per way: a Z and an X sign byte */
};

/*
 * @routine $010F3E
 *
 * Is `self` (A2) off screen in X: $FFFC22 + the X word +$20, as a signed
 * word, below -$18 or above $0158 (the original's C set; clear
 * otherwise). It keeps D0. Its callers ($01D8FA, $01DACC, $01E064) read C
 * alone.
 */
bool sor2_kind44_off_screen(uint32_t self) {
    const int16_t x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_SHADOW_X));
    return x < -0x18 || x > 0x0158;
}

/*
 * @routine $01DC24
 *
 * Take an effect slot ($00E356; its result is used whether or not one
 * was free) and link it after `prev` (A1): prev's +$1F = the slot's
 * index ((slot - $FFFA00) >> 5, a word shift). The slot gets kind $2C,
 * +$1E = $1C, the tile +$0A of `self` (A2), state 2, no link, self's
 * shadow position at +$02/+$06 with the X word + $0A (then - $14 when
 * self faces right, +$0F bit 0 clear) and the Y word - $44, +$1F = $FF
 * and animation $1C. Returns the slot (A1 and A0); its callers ($01D9F2,
 * $01D9FC, $01DA00) read nothing else.
 */
uint32_t sor2_kind44_add_shot(uint32_t prev, uint32_t self) {
    const uint32_t slot = sor2_take_effect_slot().obj;
    sor2_w8(prev + OBJ_SLOT, (uint8_t)((uint16_t)(slot - SLOTS) >> 5));
    sor2_w16(slot + OBJ_KIND, 0x002Cu);
    sor2_w8(slot + OBJ_VISIBLE, 0x1Cu);
    sor2_w16(slot + OBJ_TILE, sor2_r16(self + OBJ_TILE));
    sor2_w16(slot + OBJ_STATE, 0x0002u);
    sor2_w16(slot + OBJ_LINK, 0xFFFFu);
    sor2_w32(slot + OBJ_X, sor2_r32(self + OBJ_SHADOW_X));
    sor2_w32(slot + OBJ_Y, sor2_r32(self + OBJ_SHADOW_Y));
    sor2_w16(slot + OBJ_X, (uint16_t)(sor2_r16(slot + OBJ_X) + 0x000Au));
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) sor2_w16(slot + OBJ_X, (uint16_t)(sor2_r16(slot + OBJ_X) - 0x0014u));
    sor2_w16(slot + OBJ_Y, (uint16_t)(sor2_r16(slot + OBJ_Y) + 0xFFBCu));
    sor2_w8(slot + OBJ_SLOT, 0xFFu);
    sor2_w16(slot + OBJ_ANIM, 0x001Cu);
    return slot;
}

/* The speed for a way's sign byte `b`: 0 for 0; `speed` when 0 - b is
 * negative as a byte (b from 1 to $80, the original's BMI); else -speed. */
static uint32_t signed_speed(uint8_t b, uint32_t speed) {
    if (b == 0u) return 0u;
    if (((uint8_t)(0u - b) & 0x80u) != 0u) return speed;
    return 0u - speed;
}

/*
 * @routine $01DC8C
 *
 * Start the bounce of `self` (A2): for the way +$D2 & 7, the sign bytes
 * at $01DD04 give the Z speed +$2E and the X speed +$2A as 0 or +/- the
 * speed +$D6 << 12 (the word in the high half, shifted right 4,
 * arithmetic); +$10 = $FFFF. Then a random word ($00F6B8) of $3000 or
 * more (unsigned) is a small bounce: animation 2, +$CE = 9, +$C4 =
 * $FFFD0000, sound $0421. Below it, a big one: animation 4, +$CE = $0A,
 * +$C4 = $FFFB0000, both speeds doubled and sound $043B. (+$CE is set to
 * 6 and 7 on the way, as the original does.) Its caller ($01D924) reads
 * no register it leaves.
 */
void sor2_kind44_bounce(uint32_t self) {
    const uint16_t way = (uint16_t)((sor2_r16(self + OBJ_WAY_D2) & 7u) * 2u);
    const uint32_t speed = (uint32_t)((int32_t)((uint32_t)sor2_r16(self + OBJ_SPEED_D6) << 16) >> 4);
    const uint8_t *signs = sor2_data(WAYS + way, 2u);
    sor2_w32(self + OBJ_SPEED_Z, signed_speed(signs[0], speed));
    sor2_w32(self + OBJ_SPEED_X, signed_speed(signs[1], speed));
    sor2_w16(self + OBJ_LINK, 0xFFFFu);
    sor2_w16(self + OBJ_MOVE_CE, 0x0006u);
    sor2_w16(self + OBJ_MOVE_CE, 0x0007u);
    const uint16_t anim = (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0x0001u);
    if (sor2_random() >= 0x3000u) {
        sor2_w16(self + OBJ_ANIM, (uint16_t)(anim | 0x0002u));
        sor2_w16(self + OBJ_MOVE_CE, 0x0009u);
        sor2_w32(self + OBJ_JUMP_C4, 0xFFFD0000u);
        sor2_sound_request(0x0421u);
        return;
    }
    sor2_w16(self + OBJ_ANIM, (uint16_t)(anim | 0x0004u));
    sor2_w16(self + OBJ_MOVE_CE, 0x000Au);
    sor2_w32(self + OBJ_JUMP_C4, 0xFFFB0000u);
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) << 1);
    sor2_w32(self + OBJ_SPEED_Z, sor2_r32(self + OBJ_SPEED_Z) << 1);
    sor2_sound_request(0x043Bu);
}
