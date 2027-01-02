/* States of several kinds of enemy, and what they throw and leave behind. +$00 is an object's
 * state, +$0E its frame (bit 0: looks right), +$1E flags of its picture, +$3C its height, +$40
 * and +$44 its place, +$48 to +$54 speeds, +$58 flags of a hold, +$5C a time in which nothing
 * hits it, +$D8 whom it is after, +$DF its strength from 0 on. */
#include "sor3_b015.h"

static void state(uint32_t object, uint16_t next, uint16_t frame) {
    sor3_w16(object, next);
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | frame);
}

static void clear_bits(uint32_t at, uint8_t bits) { sor3_w8(at, (uint8_t)(sor3_r8(at) & ~bits)); }
static void set_bits(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) | bits); }

/* @routine $028D5C
 * As $021A64, but not for who is hit, lies, gets up or has no picture. */
bool sor3_look_fighter_28d5c(uint32_t object, uint32_t other, sor3_seen_t *seen) {
    const uint16_t now = sor3_r16(other);
    seen->way = 15u;
    seen->apart = now;
    if (sor3_r16(other + 0x0Au) == 0u || now >= 0x58u || now == 0x0Au || now == 6u || now == 8u) return false;
    seen->x = sor3_r16(other + 0x40u);
    seen->y = sor3_r16(other + 0x44u) & 0x1FFu;
    sor3_look_place_21aba(object, seen);
    const uint32_t ways = (uint32_t)sor3_r16(other + 0x0Eu) ^ sor3_r16(object + 0x0Eu);
    seen->way |= (uint16_t)((ways & 1u) << 2);
    return true;
}

/* @routine $028EC8
 * If it holds somebody (+$9E) of kind $0E: throw him, and stand $28 before him. */
unsigned sor3_foe_throws_28ec8(uint32_t object) {
    if ((sor3_r8(object + 0x58u) & 0x20u) == 0u) return 0u;
    const uint32_t held = sor3_r16_address(object + 0x9Eu);
    if (sor3_r16(held + 0x0Cu) != 0x0Eu) return 0u;
    const uint16_t right = sor3_r16(object + 0x0Eu) & 1u;
    sor3_w16(held, 0x32u);
    sor3_w16(held + 0x0Eu, 0x5Au | right);
    state(object, 0x1Cu, 6u);
    clear_bits(held + 0x58u, 0x80u);
    sor3_w16(object + 0x6Au, 0u);
    sor3_w8(object + 0x99u, 0u);
    sor3_w16(object + 0x40u, (uint16_t)(sor3_r16(held + 0x40u) + (right != 0u ? 0xFFD8u : 0x28u)));
    sor3_w16(object + 0x44u, (uint16_t)(sor3_r16(held + 0x44u) + 1u));
    return 1u;
}

/* @routine $028F4A */
bool sor3_target_down_28f4a(uint32_t object) {
    const uint32_t other = sor3_r32(object + 0xD8u);
    if (other == 0u) return false;
    const uint16_t now = sor3_r16(other);
    return now == 6u || now == 8u || now == 0x0Au || now == 0x50u || now == 0x54u;
}

/* 32 bytes for each strength: eight and seven of them. */
SOR3_ADDR(k_strengths_a, 0x0290F0, 0x02A532, 0x0290F0);
SOR3_ADDR(k_strengths_b, 0x02D4AC, 0x02E824, 0x02D4AC);

static void strength(uint32_t object, uint32_t table, uint32_t most) {
    const uint32_t which = sor3_r8(object + 0xDFu);
    const uint8_t *from = sor3_data(table + 32u * (which > most ? most : which), 32u);
    for (uint32_t i = 0u; i < 32u; i++) sor3_w8(object + 0xE0u + i, from[i]);
}

/* @routine $029000
 * A new enemy: his strength, and the first state by how he comes in (+$CE). */
void sor3_foe_29000(uint32_t object) {
    sor3_w16(object + 0x30u, 8u);
    strength(object, SOR3_ED(k_strengths_a), 7u);
    sor3_w16(object + 0x10u, 0xFFFFu);
    set_bits(object + 0x1Eu, 0x10u);
    sor3_w32(object + 0x3Cu, 0u);
    const uint16_t way = sor3_r16(object + 0xCEu);
    sor3_w16(object + 0xCEu, 0u);
    if (way == 2u || way == 5u) {
        clear_bits(object + 0xDEu, 1u);
        state(object, 0x26u, 0u);
    } else {
        state(object, 2u, way == 1u || way == 4u ? 2u : 0u);
    }
    sor3_w8(object + 0xABu, way >= 3u && way <= 5u ? 0u : 0xFFu);
}

/* @routine $029922
 * @routine $02DC76 */
void sor3_slot_free_29922(uint32_t object) {
    sor3_w16(object, 0u);
    sor3_w16(object + 0x0Cu, 0u);
    sor3_w8(object + 0x58u, 0u);
    sor3_w8(object + 0x1Eu, 0u);
}

/* @routine $029A40
 * Nothing. */
void sor3_part_29a40(uint32_t object) { (void)object; }

static void fly(uint32_t object, uint32_t side, uint32_t up, uint16_t next, uint16_t frame) {
    sor3_w32(object + 0x48u, side);
    sor3_w32(object + 0x4Cu, up);
    set_bits(object + 0x1Eu, 0x10u);
    state(object, next, frame);
}

/* @routine $029A42 */
void sor3_part_29a42(uint32_t object) { fly(object, 0xFFF40000u, 0xFFFC0000u, 0x0Au, 2u); }

/* @routine $029A6C */
void sor3_part_29a6c(uint32_t object) { fly(object, 0xFFF80000u, 4u << 16, 0x0Cu, 4u); }

/* @routine $029A96 */
void sor3_part_29a96(uint32_t object) { fly(object, 6u << 16, 0xFFFD0000u, 0x0Eu, 6u); }

/* @routine $02A2FA
 * Up again when the picture's steps are through. */
void sor3_foe_up_2a2fa(uint32_t object) {
    if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) return;
    state(object, 2u, 2u);
    sor3_w8(object + 0x58u, (uint8_t)((sor3_r8(object + 0x58u) & 0xEFu) | 0x80u));
    clear_bits(object + 0x6Fu, 8u);
    sor3_w16(object + 0xCEu, 0u);
    sor3_w16(object + 0xD0u, 0u);
    sor3_w16(object + 0x96u, 0u);
    if ((sor3_r8(object + 0xDEu) & 8u) != 0u) sor3_w16(object + 0x5Cu, 0x1Eu);
}

/* @routine $02C148
 * A copy of an enemy, which then goes three frames behind him. Leaves D1.w = $FFFF ($02BEE6). */
void sor3_shadow_start_2c148(uint32_t object, uint32_t shadow) {
    for (uint32_t i = 0u; i < 256u; i += 4u) sor3_w32(shadow + i, sor3_r32(object + i));
    state(shadow, 0x36u, 0x62u);
    set_bits(shadow + 0xDEu, 1u);
    sor3_w16(shadow + 0x5Cu, (uint16_t)(sor3_r16(shadow + 0x5Cu) - 2u));
    const uint16_t x = sor3_r16(object + 0x40u), y = sor3_r16(object + 0x44u);
    for (uint32_t i = 0u; i < 6u; i += 2u) {
        sor3_w16(shadow + 0x94u + i, x);
        sor3_w16(shadow + 0x9Au + i, y);
    }
}

/* @routine $02CA4A
 * @routine $02DB46
 * Turned round when the picture's steps are through. */
void sor3_foe_turned_2ca4a(uint32_t object) {
    clear_bits(object + 0x58u, 0x80u);
    if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) return;
    sor3_w16(object + 0x5Cu, 0x1Eu);
    clear_bits(object + 0xDEu, 1u);
    sor3_w8(object + 0x58u, (uint8_t)((sor3_r8(object + 0x58u) & 0xCFu) | 0x80u));
    sor3_w16(object + 0xCEu, 0u);
    sor3_w16(object + 0xD0u, 0u);
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) ^ 1u);
    sor3_w16(object, 2u);
}

/* @routine $02CE60
 * Go where the one at +$A2 was three frames ago, for the time +$5C. */
void sor3_shadow_follow_2ce60(uint32_t object) {
    if (sor3_r16(object + 0x5Cu) == 0u) {
        sor3_slot_free_29922(object);
        return;
    }
    const uint32_t other = sor3_r32(object + 0xA2u);
    for (uint32_t i = 0u; i < 8u; i += 4u) { /* +$40 and the list at +$94, then +$44 and +$9A */
        const uint32_t list = object + 0x94u + i + i / 2u;
        sor3_w16(object + 0x40u + i, sor3_r16(list));
        sor3_w16(list, sor3_r16(list + 2u));
        sor3_w16(list + 2u, sor3_r16(list + 4u));
        sor3_w16(list + 4u, sor3_r16(other + 0x40u + i));
    }
    sor3_face_way_210f2(object, sor3_r16(other + 0x0Eu));
}

/* @routine $02CFAA */
void sor3_foe_seen_again_2cfaa(uint32_t object) {
    clear_bits(object + 0x5Au, 0x10u);
    clear_bits(object + 0xDEu, 1u);
    clear_bits(object + 0x0Au, 0x80u);
    state(object, 0x2Cu, 0x66u);
    sor3_w32(object + 0x48u, 0u);
    sor3_w32(object + 0x4Cu, 0u);
}

/* @routine $02D0BE */
void sor3_foe_lies_2d0be(uint32_t object) {
    sor3_w32(object + 0x40u, sor3_r32(object + 0x40u) + sor3_r32(object + 0x38u));
    sor3_w32(object + 0x38u, 0u);
    sor3_w32(object + 0x3Cu, 0u);
    state(object, 8u, 2u);
    clear_bits(object + 0x58u, 0x80u);
    sor3_w16(object + 0x7Eu, 0x14u);
}

/* @routine $02D0EE
 * Flicker for a time, then the slot is free. */
void sor3_foe_fades_2d0ee(uint32_t object) {
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | 2u);
    const uint16_t left = (uint16_t)(sor3_r16(object + 0x7Eu) - 1u);
    sor3_w16(object + 0x7Eu, left);
    if ((left & 0x8000u) != 0u) {
        sor3_slot_free_29922(object);
    } else if ((sor3_r8(0xFFF608) & 1u) == 0u) {
        sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) ^ 0x10u);
    }
}

/* @routine $02D3F4
 * As $029000 for another kind. */
void sor3_foe_start_2d3f4(uint32_t object) {
    sor3_w16(object + 0x30u, 8u);
    strength(object, SOR3_ED(k_strengths_b), 6u);
    sor3_w16(object + 0x10u, 0xFFFFu);
    set_bits(object + 0x1Eu, 0x10u);
    const uint16_t way = sor3_r16(object + 0xCEu);
    sor3_w16(object + 0xCEu, 0u);
    if (way == 2u || way == 3u) {
        clear_bits(object + 0xDEu, 1u);
        state(object, 0x26u, way == 2u ? 0x54u : 0u);
    } else {
        state(object, 2u, way == 1u ? 2u : 0u);
        set_bits(object + 0x58u, 0x80u);
    }
}

/* @routine $02F164
 * Whether the two stand back to back. */
bool sor3_back_to_it_2f164(uint32_t object, uint32_t other) {
    const uint16_t x = sor3_r16(object + 0x40u), his = sor3_r16(other + 0x40u);
    const bool right = (sor3_r8(object + 0x0Fu) & 1u) != 0u, his_right = (sor3_r8(other + 0x0Fu) & 1u) != 0u;
    return x != his && right == (x < his) && his_right == (x > his);
}

/* @routine $02F1AE
 * @routine $02FBC4 */
void sor3_face_way_2f1ae(uint32_t object, uint16_t way) { sor3_face_way_210f2(object, way); }

/* @routine $02F1C0
 * @routine $02FBD6
 * A random number of its own. */
uint8_t sor3_own_random_2f1c0(uint32_t object) {
    const uint16_t next = (uint16_t)(5u * sor3_r16(object + 0xA0u) + 0x3711u);
    sor3_w16(object + 0xA0u, next);
    return (uint8_t)(next >> 8);
}

/* For each of 8 ways round, which way it goes down and to the side (-1, 0, 1). */
SOR3_ADDR(k_ways, 0x02FB6A, 0x030E4C, 0x02FB6A);

/* @routine $02FAFC
 * Go the way +$D2 with the speed +$D6. */
void sor3_foe_hover_2fafc(uint32_t object) {
    const uint8_t *way = sor3_data(SOR3_ED(k_ways) + 2u * (sor3_r16(object + 0xD2u) & 7u), 2u);
    const uint32_t speed = (uint32_t)((int32_t)((uint32_t)sor3_r16(object + 0xD6u) << 16) >> 4);
    for (uint32_t i = 0u; i < 2u; i++) {
        const int8_t to = (int8_t)way[i];
        sor3_w32(object + 0x4Cu - 4u * i, to == 0 ? 0u : to > 0 ? speed : 0u - speed);
    }
    sor3_w16(object + 0x10u, 0xFFFFu);
    state(object, 0x20u, 0x42u);
    sor3_w32(object + 0x90u, 0xFFFE0000u);
}
