/*
 * Enemy kind $3A (table $0207F2; M2.2c, Stage 3 on): its chain of seven
 * sprite slots at $FFFA00 (+$1F links each to the next) and its throw.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_X = 0x02u,        /* long: a slot's X */
    OBJ_Y = 0x06u,        /* long: a slot's Y */
    OBJ_TILE = 0x0Au,     /* word */
    OBJ_KIND = 0x0Cu,     /* word */
    OBJ_ANIM = 0x0Eu,     /* word */
    OBJ_LINK = 0x10u,     /* word: $FFFF for none */
    OBJ_VISIBLE = 0x1Eu,  /* byte */
    OBJ_SLOT = 0x1Fu,     /* byte: the next slot's index; 0 or less ends */
    OBJ_SHADOW_X = 0x20u, /* long */
    OBJ_SHADOW_Y = 0x24u, /* long */
    OBJ_SPEED_X = 0x2Au,  /* long */
    OBJ_SPEED_Z = 0x2Eu,  /* long */
    OBJ_Z = 0x5Eu,        /* long */
    OBJ_SPEED_Y = 0xAAu,  /* long */
    OBJ_COUNT_D0 = 0xD0u, /* word */
    SLOTS = 0xFFFFFA00u,  /* the sprite slots, 32 bytes each */
    SAG_TABLE = 0x020918u, /* longs: each link's sag in Y */
};

/*
 * @routine $020884
 *
 * Take an effect slot ($00E356; its result is used whether or not one
 * was free) and link it after `prev` (A1): prev's +$1F = the slot's
 * index ((slot - $FFFA00) >> 5, a word shift). The slot gets kind $3A,
 * +$1E = 0, the tile +$0A of `self` (A2), state 2, no link, +$1F = $FF
 * and animation $1C. Returns the slot (A1 and A0), which the next call
 * takes as prev; its callers ($02085E and the six after it) read
 * nothing else.
 */
uint32_t sor2_kind58_add_link(uint32_t prev, uint32_t self) {
    const uint32_t slot = sor2_take_effect_slot().obj;
    sor2_w8(prev + OBJ_SLOT, (uint8_t)((uint16_t)(slot - SLOTS) >> 5));
    sor2_w16(slot + OBJ_KIND, 0x003Au);
    sor2_w8(slot + OBJ_VISIBLE, 0u);
    sor2_w16(slot + OBJ_TILE, sor2_r16(self + OBJ_TILE));
    sor2_w16(slot + OBJ_STATE, 0x0002u);
    sor2_w16(slot + OBJ_LINK, 0xFFFFu);
    sor2_w8(slot + OBJ_SLOT, 0xFFu);
    sor2_w16(slot + OBJ_ANIM, 0x001Cu);
    return slot;
}

/*
 * @routine $0208C4
 *
 * Place the chain of `self` (A2) evenly between its position (shadow X
 * +$20; Y = +$24 + height +$5E - $20, all 16.16) and the fixed point
 * ($0560, $0060): one eighth of the distance (arithmetic shifts) a link,
 * each link's Y plus its long from $020918, following +$1F (signed, 0 or
 * less ends). Its callers ($02087A, $020A02) read no register it leaves.
 */
void sor2_kind58_place_links(uint32_t self) {
    uint32_t x = sor2_r32(self + OBJ_SHADOW_X);
    uint32_t y = sor2_r32(self + OBJ_SHADOW_Y) + sor2_r32(self + OBJ_Z) - 0x00200000u;
    const uint32_t dx = (uint32_t)((int32_t)(0x05600000u - x) >> 3);
    const uint32_t dy = (uint32_t)((int32_t)(0x00600000u - y) >> 3);
    uint32_t obj = self;
    uint32_t sag = SAG_TABLE;
    for (;;) {
        const int8_t next = (int8_t)sor2_r8(obj + OBJ_SLOT);
        if (next <= 0) return;
        obj = SLOTS + (uint32_t)(int32_t)(int16_t)(uint16_t)((uint16_t)(int16_t)next << 5);
        x += dx;
        y += dy;
        const uint32_t ly = sor2_be32(sor2_data(sag, 4u)) + y;
        sag += 4u;
        sor2_w32(obj + OBJ_X, x);
        sor2_w32(obj + OBJ_Y, ly);
    }
}

/* The 68000's DIVS.W: `num` / `den` signed; the quotient's low word, or
 * `num`'s own low word when the quotient overflows 16 bits (the register
 * is left as it was). */
static uint16_t divs_low(uint32_t num, int16_t den) {
    const int32_t q = (int32_t)num / den;
    if (q > 32767 || q < -32768) return (uint16_t)num;
    return (uint16_t)q;
}

/*
 * @routine $020A08
 *
 * Aim the throw of `self` (A2) at a random point: X $04C0 + a random
 * number below $0140, Y $00B8 + one below $20, height $FFDF + one below
 * $20 ($00F6A0, in that order; all in high words), less self's +$20,
 * +$24 and +$5E. Each difference / $0500 (DIVS.W, the quotient
 * sign-extended) times 16 goes to the speeds +$2A, +$AA and +$2E; +$D0
 * = $50. Its caller ($0209E6) reads no register it leaves.
 */
void sor2_kind58_aim_throw(uint32_t self) {
    uint32_t tx = 0x04C00000u + ((uint32_t)sor2_random_below(0x0140u) << 16);
    uint32_t ty = 0x00B80000u + ((uint32_t)sor2_random_below(0x0020u) << 16);
    uint32_t tz = 0xFFDF0000u + ((uint32_t)sor2_random_below(0x0020u) << 16);
    tx -= sor2_r32(self + OBJ_SHADOW_X);
    ty -= sor2_r32(self + OBJ_SHADOW_Y);
    tz -= sor2_r32(self + OBJ_Z);
    sor2_w32(self + OBJ_SPEED_X, ((uint32_t)(int32_t)(int16_t)divs_low(tx, 0x0500) << 4));
    sor2_w32(self + OBJ_SPEED_Y, ((uint32_t)(int32_t)(int16_t)divs_low(ty, 0x0500) << 4));
    sor2_w32(self + OBJ_SPEED_Z, ((uint32_t)(int32_t)(int16_t)divs_low(tz, 0x0500) << 4));
    sor2_w16(self + OBJ_COUNT_D0, 0x0050u);
}
