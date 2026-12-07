/*
 * Enemy kind $2C (table $01D58E; M2.2c, Stage 7 on): its screen test
 * and the shot it fires.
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
    CAMERA_X = 0xFFFFFC22u, /* word */
    SLOTS = 0xFFFFFA00u,  /* the sprite slots, 32 bytes each */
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
