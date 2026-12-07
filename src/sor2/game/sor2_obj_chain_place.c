/*
 * SoR2 native game logic: placing the slots of an object's chain around
 * it, and the hit probe at a slot (Stage 7 objects, $01E0xx-$01E3xx)
 * (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_SCREEN_X = 0x02u,  /* long */
    OBJ_SCREEN_Y = 0x06u,  /* long */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 faces left */
    OBJ_SLOT_CMD = 0x1Eu,  /* byte */
    OBJ_LINK = 0x1Fu,      /* byte: the next slot of the chain */
    OBJ_X = 0x20u,         /* long: X in the stage, 16.16 */
    OBJ_Y = 0x24u,         /* long: depth, 16.16 */
    OBJ_DAMAGE = 0x28u,    /* word */
    OBJ_FLAGS_32 = 0x32u,  /* byte */
    OBJ_THROWER = 0x34u,   /* long */
    OBJ_FLAGS_49 = 0x49u,  /* byte */
    OBJ_HIT = 0x4Au,       /* byte: nonzero once it hit */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_HALF_W = 0x66u,    /* word */
    OBJ_HALF_H = 0x68u,    /* word */
    OBJ_HALF_D = 0x6Au,    /* word */
    OBJ_6C = 0x6Cu,        /* word */
    OBJ_6E = 0x6Eu,        /* word */
    OBJ_70 = 0x70u,        /* word */
    SLOTS = 0xFFFFFA00u,   /* $20 bytes a slot */
    PART_Y_OFFSET = 0x00440000u,
    PART_X_OFFSET = 0x000Au,
    PROBE_HALF = 8u,
    PROBE_DAMAGE = 0x14u,
    PROBE_HIT_6C = 0x0703u,
    SOUND_PROBE_HIT = 0x0441u,
};

/* The slot `obj`'s +$1F names: $FFFA00 + 32 * the signed byte. */
static uint32_t next_slot(uint32_t obj) {
    const int8_t link = (int8_t)sor2_r8(obj + OBJ_LINK);
    return SLOTS + (uint32_t)(int32_t)(int16_t)(uint16_t)((uint16_t)(int16_t)link << 5);
}

/*
 * @routine $01E324
 *
 * Place the slot `part` (A0) of `self` (A2): its screen X +$02 = `dx`
 * (D2) + `x_off` (D0) + self's X +$20, its screen Y +$06 = `dy` (D1) -
 * $00440000 + self's Y +$24 (longs). Its caller ($01E2F4) reads A0
 * afterwards, which it does not change, and no other register.
 */
void sor2_chain_place_xy(uint32_t self, uint32_t part, uint32_t x_off, uint32_t dy, uint32_t dx) {
    sor2_w32(part + OBJ_SCREEN_X, dx + x_off + sor2_r32(self + OBJ_X));
    sor2_w32(part + OBJ_SCREEN_Y, dy - PART_Y_OFFSET + sor2_r32(self + OBJ_Y));
}

/*
 * @routine $01E314
 *
 * The next slot of the chain from `obj` (A0; +$1F), placed as $01E324
 * places it, which it falls into. Returns that slot (A0), which its
 * callers ($01E2FC, $01E308, and the code before it, which falls into
 * it) pass to the next call; they read no other register it leaves.
 */
uint32_t sor2_chain_next_xy(uint32_t self, uint32_t obj, uint32_t x_off, uint32_t dy, uint32_t dx) {
    const uint32_t part = next_slot(obj);
    sor2_chain_place_xy(self, part, x_off, dy, dx);
    return part;
}

/*
 * @routine $01E1CA
 *
 * Place the slot `part` (A0) of `self` (A2) across: its screen X +$02 =
 * self's X +$20 + ((`d` (D0.W) + $0A) << 16), the offset negated when
 * self faces right (bit 0 of +$0F clear). Its caller ($01E1A0) reads A0
 * afterwards, which it does not change, and no other register (it
 * replaces D0's low word, and D0's high word comes from it alone).
 */
void sor2_chain_place_x(uint32_t self, uint32_t part, uint16_t d) {
    uint32_t off = (uint32_t)(uint16_t)(d + PART_X_OFFSET) << 16;
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) off = 0u - off;
    sor2_w32(part + OBJ_SCREEN_X, off + sor2_r32(self + OBJ_X));
}

/*
 * @routine $01E1BA
 *
 * The next slot of the chain from `obj` (A0; +$1F), placed across as
 * $01E1CA places it, which it falls into. Returns that slot (A0), which
 * its callers ($01E1AA, $01E1B2, and the code before it, which falls
 * into it) pass to the next call; they read no other register it leaves.
 */
uint32_t sor2_chain_next_x(uint32_t self, uint32_t obj, uint16_t d) {
    const uint32_t part = next_slot(obj);
    sor2_chain_place_x(self, part, d);
    return part;
}

/*
 * @routine $01E33E
 *
 * A hit probe of `self` (A2) at its slot `part` (A0): a free item object
 * ($010F6C; none: nothing) gets +$32 = 2 (thrown by an enemy), X +$20 and
 * screen X +$02 the slot's +$02, Y +$24 self's, screen Y +$06 the slot's
 * +$06, height +$5E = that - self's Y, thrower +$34 = self, half sizes
 * +$66, +$68, +$6A of 8, damage +$28 $14, self's animation, +$4A cleared;
 * then the thrown object's hit test ($004B92). When it hit (+$4A), self
 * gets bit 3 of +$49, +$6C = $0703, +$6E = the slot's X word - self's
 * (negated when self faces right), +$70 = self's Y word - the slot's +$06
 * word, and sound $0441. The item object is freed again (state, +$49 and
 * +$1E cleared). Its callers ($01E0A6, $01E11C, $01E24C) read A0 after
 * it, which it gives back unchanged, and no other register.
 */
void sor2_chain_hit_probe(uint32_t self, uint32_t part) {
    const sor2_slot_t s = sor2_take_item_slot();
    if (!s.found) return;
    const uint32_t probe = s.obj;
    sor2_w8(probe + OBJ_FLAGS_32, 0u);
    sor2_w8(probe + OBJ_FLAGS_32, (uint8_t)(sor2_r8(probe + OBJ_FLAGS_32) | 0x02u));
    sor2_w32(probe + OBJ_SCREEN_X, sor2_r32(part + OBJ_SCREEN_X));
    sor2_w32(probe + OBJ_X, sor2_r32(part + OBJ_SCREEN_X));
    const uint32_t y = sor2_r32(self + OBJ_Y);
    sor2_w32(probe + OBJ_Y, y);
    const uint32_t sy = sor2_r32(part + OBJ_SCREEN_Y);
    sor2_w32(probe + OBJ_SCREEN_Y, sy);
    sor2_w32(probe + OBJ_HEIGHT, sy - y);
    sor2_w32(probe + OBJ_THROWER, self);
    sor2_w16(probe + OBJ_HALF_W, PROBE_HALF);
    sor2_w16(probe + OBJ_HALF_H, PROBE_HALF);
    sor2_w16(probe + OBJ_HALF_D, PROBE_HALF);
    sor2_w16(probe + OBJ_DAMAGE, PROBE_DAMAGE);
    sor2_w16(probe + OBJ_ANIM, sor2_r16(self + OBJ_ANIM));
    sor2_w8(probe + OBJ_HIT, 0u);
    sor2_thrown_hit_test(probe);
    if (sor2_r8(probe + OBJ_HIT) != 0u) {
        sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x08u));
        sor2_w16(self + OBJ_6C, PROBE_HIT_6C);
        uint16_t dx = (uint16_t)(sor2_r16(part + OBJ_SCREEN_X) - sor2_r16(self + OBJ_X));
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) dx = (uint16_t)(0u - dx);
        sor2_w16(self + OBJ_6E, dx);
        sor2_w16(self + OBJ_70, (uint16_t)(sor2_r16(self + OBJ_Y) - sor2_r16(part + OBJ_SCREEN_Y)));
        sor2_sound_request(SOUND_PROBE_HIT);
    }
    sor2_w16(probe + OBJ_STATE, 0u);
    sor2_w8(probe + OBJ_FLAGS_49, 0u);
    sor2_w8(probe + OBJ_SLOT_CMD, 0u);
}
