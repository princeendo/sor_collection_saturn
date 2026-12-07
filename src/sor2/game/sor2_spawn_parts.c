/*
 * SoR2 native game logic: an object of kind $38 put together from one
 * enemy object and four effect-slot parts (M2.2c, Stage 2 on): items of
 * kind $8A ($010D76, $011D72), enemies ($01D1C8, $01DDB4) and Stage 3's
 * ($020BC6).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    EFFECT_BASE = 0xFFFFFA00u, /* the parts' link +$1F counts $20 bytes from here */
    OBJ_STATE = 0x00u,         /* word */
    OBJ_POS_X = 0x02u,         /* long */
    OBJ_POS_Y = 0x06u,         /* long */
    OBJ_TILES = 0x0Au,         /* word */
    OBJ_KIND = 0x0Cu,          /* word */
    OBJ_ANIM = 0x0Eu,          /* word */
    OBJ_LINK = 0x10u,          /* word: $FFFF for none */
    OBJ_ANIM_END = 0x1Eu,      /* byte */
    OBJ_NEXT = 0x1Fu,          /* byte: the next part, or $FF */
    OBJ_SHADOW_X = 0x20u,      /* long */
    OBJ_SHADOW_Y = 0x24u,      /* long */
    OBJ_HEIGHT = 0x5Eu,        /* long */
    PARTS_FREE = 4u,           /* effect slots the parts need */
    KIND_PARTS = 0x38u,
    ANIM_BODY = 0x30u,
    TILES_PARTS = 0x06E0u,
    ANIM_END_PARTS = 0x1Cu,
};

/* $018C54's +$1F link to an effect slot: its index from $FFFA00 by $20. */
static uint8_t part_index(uint32_t part) {
    return (uint8_t)((uint16_t)(part - EFFECT_BASE) >> 5);
}

/*
 * @routine $018D9A
 *
 * One part of $018C54's object: kind $38, tiles $06E0, link +$10 $FFFF,
 * at (x, y) (+$02, +$06), +$1E $1C less bit 4 ($0C). Its only callers are
 * in $018C54.
 */
static void place_part(uint32_t part, uint32_t x, uint32_t y) {
    sor2_w16(part + OBJ_KIND, KIND_PARTS);
    sor2_w8(part + OBJ_ANIM_END, ANIM_END_PARTS);
    sor2_w16(part + OBJ_TILES, TILES_PARTS);
    sor2_w16(part + OBJ_LINK, 0xFFFFu);
    sor2_w32(part + OBJ_POS_X, x);
    sor2_w32(part + OBJ_POS_Y, y);
    sor2_w8(part + OBJ_ANIM_END, (uint8_t)(sor2_r8(part + OBJ_ANIM_END) & ~0x10u));
}

/*
 * @routine $018C54
 *
 * Put together an object of kind $38: with x (D0) nonzero, at shadow
 * (x, y) (D1) on the ground; with x = 0, at `self`'s (A2) shadow +$20,
 * +$24, its height +$5E's high word kept (low word cleared), its parts at
 * the shadow X and the shadow Y plus the whole height. Nothing happens
 * unless four effect slots are free ($00E390) and an enemy object is
 * ($00E3B4). The enemy object and four effect slots ($00E356; each state
 * word = `state`, D2) become: the body (the enemy object, animation $30
 * at the shadow, +$D2/+$D4 = `d4` (D3), +$D6 = $0F, its flags cleared)
 * and parts with animations $30, $31, $32 and $34, linked in that order
 * through +$1F (the body to the first part; the last $FF). It restores
 * D4-D7 and A0-A4; its callers read no register it leaves.
 */
void sor2_spawn_parts(uint32_t self, uint32_t x, uint32_t y, uint16_t state, uint16_t d3) {
    uint32_t px = x, py = y, height = 0u;
    if (x == 0u) {
        x = sor2_r32(self + OBJ_SHADOW_X);
        y = sor2_r32(self + OBJ_SHADOW_Y);
        height = sor2_r32(self + OBJ_HEIGHT);
        px = x;
        py = height + y;
    }
    if (sor2_count_free_effects() < PARTS_FREE) return;
    const sor2_slot_t body_slot = sor2_take_any_enemy_slot();
    if (!body_slot.found) return;
    const uint32_t body = body_slot.obj;
    sor2_w16(body + OBJ_STATE, state);
    uint32_t part[4];
    for (unsigned i = 0; i < 4u; i++) {
        part[i] = sor2_take_effect_slot().obj;
        sor2_w16(part[i] + OBJ_STATE, state);
    }
    sor2_w32(body + OBJ_SHADOW_X, x);
    sor2_w32(body + OBJ_SHADOW_Y, y);
    sor2_w32(body + OBJ_HEIGHT, height & 0xFFFF0000u);
    sor2_w16(body + OBJ_KIND, KIND_PARTS);
    sor2_w16(body + OBJ_ANIM, ANIM_BODY);
    sor2_w8(body + OBJ_ANIM_END, ANIM_END_PARTS);
    sor2_w16(body + OBJ_TILES, TILES_PARTS);
    sor2_w8(body + 0x49u, 0u);
    sor2_w32(body + OBJ_POS_X, sor2_r32(body + OBJ_SHADOW_X));
    sor2_w32(body + OBJ_POS_Y, sor2_r32(body + OBJ_SHADOW_Y));
    sor2_w16(body + 0x82u, 0u);
    sor2_w16(body + 0x90u, 0u);
    sor2_w16(body + 0x80u, 0u);
    sor2_w16(body + 0xA8u, 0u);
    sor2_w16(body + 0x78u, 0u);
    sor2_w8(body + 0x32u, 0u);
    sor2_w8(body + 0xDEu, 0u);
    sor2_w16(body + 0xD0u, 0u);
    sor2_w16(body + 0xD4u, d3);
    sor2_w16(body + 0xD6u, 0x000Fu);
    sor2_w16(body + 0xD2u, d3);
    static const uint8_t anims[4] = {0x30u, 0x31u, 0x32u, 0x34u};
    sor2_w8(body + OBJ_NEXT, part_index(part[0]));
    for (unsigned i = 0; i < 4u; i++) {
        place_part(part[i], px, py);
        sor2_w16(part[i] + OBJ_ANIM, anims[i]);
        sor2_w8(part[i] + OBJ_NEXT, i < 3u ? part_index(part[i + 1u]) : 0xFFu);
    }
}
