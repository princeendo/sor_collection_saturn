/* Blows, holds and boxes that all enemies, things and players share. +$0C is an object's kind,
 * +$0E its frame (bit 0: looks right), +$20 to +$26 the box of its blow and +$28 to +$2E the one
 * where it is hit (left, right, far, near), +$3C its height, +$40 and +$44 its place, +$58 flags
 * of a hold, +$5E whom it holds, +$60 who holds it. */
#include "sor3_b030.h"

#include "sor3_b004.h"
#include "sor3_b007.h"
#include "sor3_b011.h"
#include "sor3_b013.h"
#include "sor3_b014.h"

static void frame(uint32_t object, uint16_t which) {
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | which);
}

static void add32(uint32_t at, uint32_t by) {
    sor3_w32(at, sor3_r32(at) + by);
}

static void flags_on(uint32_t at, uint8_t bits) {
    sor3_w8(at, sor3_r8(at) | bits);
}

/* Two stretches meet. The first border is compared by the sign of a difference of 16 bits, the
 * second as signed numbers. */
static bool meet(uint16_t low, uint16_t high, uint16_t other_low, uint16_t other_high) {
    return ((other_high - low) & 0x8000u) == 0u && (int16_t)other_low <= (int16_t)high;
}

/* `object` holds `other`, which notes from which side. */
static void hold(uint32_t object, uint32_t other) {
    const uint8_t right = sor3_r8(object + 0x0Fu) & 1u;
    sor3_w8(other + 0x58u, (uint8_t)((sor3_r8(other + 0x58u) & 0xFEu) | 0x10u | (right ^ 1u)));
    flags_on(object + 0x58u, 0x20u);
    sor3_w16(object + 0x5Eu, (uint16_t)other);
    sor3_w16(object + 0x60u, 0u);
    sor3_w16(other + 0x60u, (uint16_t)object);
    sor3_w16(other + 0x5Eu, 0u);
}

/* Somebody who stands free on the floor and can be fought. */
static bool stands_free(uint32_t other) {
    return sor3_r16(other + 0x5Cu) == 0u && (sor3_r8(other + 0x58u) & 0xB0u) == 0x80u &&
           sor3_r16(other + 0x3Cu) == 0u;
}

/* @routine $022FB2 */
uint16_t sor3_random_below_22fb2(uint16_t n) {
    return n == 0u ? 0u : (uint16_t)((uint32_t)sor3_random_word_22fc8() * n >> 16);
}

/* @routine $023008
 * The first thing on the floor that an object stands at. `left` is what $0118F6 leaves of the last
 * thing that it was asked for: how far its border is, and the sum of both depths or, if it is
 * beyond, only the thing's. */
uint32_t sor3_thing_reached_23008(uint32_t object, uint16_t left[2]) {
    if (sor3_out_of_view_22fe0(object)) return 0u;
    for (uint32_t thing = 0xFFFFE700u; thing < 0xFFFFEA00u; thing += 0x80u) {
        if ((sor3_r8(thing + 0x5Bu) & 0x81u) != 0x80u || (sor3_r8(thing + 0x58u) & 0x80u) == 0u) continue;
        const uint16_t mine = sor3_r16(object + 0x30u), its = sor3_r16(thing + 0x30u);
        left[0] = (uint16_t)(mine + sor3_r16(object + 0x44u) - sor3_r16(thing + 0x44u) + its);
        left[1] = (left[0] & 0x8000u) != 0u ? its : (uint16_t)(2u * (mine + its));
        if (sor3_near_118f6(object, thing) < 0) continue;
        if (((sor3_r16(object + 0x28u) - sor3_r16(thing + 0x2Au)) & 0x8000u) == 0u) continue;
        if (((sor3_r16(object + 0x2Au) - sor3_r16(thing + 0x28u)) & 0x8000u) != 0u) continue;
        if (sor3_r16(thing + 0x0Cu) >= 0x4Eu) return thing;
    }
    return 0u;
}

/* @routine $02330C
 * @routine JP $02402A
 * Without strength it lies for a while, then for so many frames more, and is gone. In Japan it
 * blinks meanwhile, and every kind but $1C draws a random number that nothing uses. */
void sor3_foe_lies_dead_2330c(uint32_t object) {
    sor3_w8(object + 0x6Cu, 0u);
    const uint16_t left = (uint16_t)(sor3_r16(object + 0xD0u) - 1u);
    sor3_w16(object + 0xD0u, left);
    if ((left & 0x8000u) == 0u) return;
    sor3_w16(object + 0xD0u, 0u);
    const bool japan = sor3_edition == SOR3_JP;
    if (japan && sor3_r16(object + 0x0Cu) != 0x1Cu) (void)sor3_random_word_22fc8();
    const uint16_t frames = (uint16_t)(sor3_r16(object + 0x68u) - 1u);
    sor3_w16(object + 0x68u, frames);
    if (frames == 0u) {
        sor3_w8(0xFFF60Au, 0u);
        sor3_part_end_23328(object);
    } else if (japan) {
        const uint8_t flags = sor3_r8(object + 0x1Eu) & 0xEFu;
        sor3_w8(object + 0x1Eu, (frames & 2u) != 0u ? flags | 0x10u : flags);
    }
}

/* @routine $0240E6
 * It falls, $4000 faster each frame, and is gone below the floor. +$8A: how often its strength is
 * filled up again. */
void sor3_part_falls_240e6(uint32_t object) {
    const uint32_t height = sor3_r32(object + 0x3Cu) + sor3_r32(object + 0x4Cu);
    sor3_w32(object + 0x3Cu, height);
    if (height >> 16 <= 0xF000u && height >> 16 > 0x40u) {
        sor3_hit_voice(object);
        sor3_part_end_23328(object);
        return;
    }
    const uint32_t speed = sor3_r32(object + 0x4Cu) + (16u << 10);
    sor3_w32(object + 0x4Cu, speed >> 16 < 0x10u ? speed : 0x10u << 16);
    uint8_t strength = sor3_r8(object + 0x6Cu);
    if (strength == 0u) return;
    strength--;
    const uint16_t lives = sor3_r16(object + 0x8Au);
    if (strength == 0u && lives != 0u) {
        sor3_w16(object + 0x8Au, lives - 1u);
        strength = 0x34u;
        sor3_w8(object + 0x6Du, 0x34u);
    }
    sor3_w8(object + 0x6Cu, strength);
}

/* Per kind the address of the boxes of its blows: 8 bytes each, for looking left and right. */
SOR3_ADDR(k_blows, 0x04D166, 0x04B8A8, 0x04D166);

/* @routine $024272
 * The boxes of an object, from its frame: where it hits, and by $0242E6 where it is hit. */
void sor3_object_boxes_24272(uint32_t object) {
    if (sor3_r16(object) == 0u) return;
    const uint32_t blow = sor3_r8(object + 0x33u);
    if (blow == 0u) {
        sor3_w32(object + 0x20u, 0u);
        sor3_w32(object + 0x24u, 0u);
    } else {
        const uint32_t kind = SOR3_ED(k_blows) + (uint32_t)(int16_t)(uint16_t)(2u * sor3_r16(object + 0x0Cu));
        const uint32_t side = (sor3_r8(object + 0x0Fu) & 1u) != 0u ? 4u : 0u;
        const uint8_t *box = sor3_data(sor3_be32(sor3_data(kind, 4u)) + 8u * blow + side, 4u);
        const uint16_t left = (uint16_t)(sor3_r16(object + 0x02u) + (uint32_t)(int8_t)box[0]);
        const uint16_t far = (uint16_t)(sor3_r16(object + 0x06u) + (uint32_t)(int8_t)box[2]);
        sor3_w16(object + 0x20u, left);
        sor3_w16(object + 0x22u, (uint16_t)(left + (uint32_t)(int8_t)box[1]));
        sor3_w16(object + 0x24u, far);
        sor3_w16(object + 0x26u, (uint16_t)(far + (uint32_t)(int8_t)box[3]));
    }
    sor3_object_box(object);
}

/* @routine $0248E8 */
uint32_t sor3_hold_one_248e8(uint32_t object, uint32_t from, uint16_t more) {
    for (uint32_t i = 0u; i <= more; i++, from += 0x100u) {
        if ((uint16_t)from == (uint16_t)object || !stands_free(from)) continue;
        if (sor3_out_of_view_22fe0(object) || sor3_off_screen(from) || sor3_near_118f6(object, from) < 0) continue;
        if (!meet(sor3_r16(object + 0x28u), sor3_r16(object + 0x2Au), sor3_r16(from + 0x28u),
                  sor3_r16(from + 0x2Au))) continue;
        hold(object, from);
        break;
    }
    return from;
}

/* @routine $024990
 * Take hold of another if the middle of `object` is in him. */
bool sor3_hold_it_24990(uint32_t object, uint32_t other) {
    if (!stands_free(other) || sor3_near_118f6(object, other) < 0) return false;
    if (sor3_out_of_view_22fe0(object) || sor3_off_screen(other)) return false;
    const uint16_t x = sor3_r16(object + 0x40u);
    if ((int16_t)x > (int16_t)sor3_r16(other + 0x2Au)) return false;
    if (((x - sor3_r16(other + 0x28u)) & 0x8000u) != 0u) return false;
    hold(object, other);
    return true;
}

/* How far beside the one that is held, for each kind, looking left and right: held from the
 * front and from behind. */
SOR3_ADDR(k_before, 0x024DB6, 0x025AE8, 0x024DB6);
SOR3_ADDR(k_behind, 0x024E52, 0x025B84, 0x024E52);

/* @routine $024C58
 * A hold has begun: both change their states. */
unsigned sor3_hold_begins_24c58(uint32_t object) {
    const uint8_t flags = sor3_r8(object + 0x58u);
    if ((flags & 0x10u) != 0u) {
        sor3_w8(object + 0x6Fu, sor3_r8(object + 0x6Fu) & 0xFEu);
        sor3_drop_11dfe(object);
        sor3_w16(object + 0x68u, 10u);
        const uint32_t holder = sor3_r16_address(object + 0x60u);
        const uint16_t kind = sor3_r16(object + 0x0Cu);
        if (kind == 0x0Eu && sor3_r16(holder + 0x0Cu) == 0x16u) {
            sor3_w16(object + 0x0Eu, 6u);
            sor3_w16(object, 0x32u);
            return 1u;
        }
        const bool behind = ((sor3_r16(object + 0x0Eu) ^ sor3_r16(holder + 0x0Eu)) & 1u) == 0u;
        frame(object, behind ? 0x0Eu : 0x0Cu);
        sor3_w16(object, behind ? 0x0Eu : 0x0Cu);
        if (kind == 0x40u) {
            sor3_w16(object + 0x0Au, 9338u);
            flags_on(object + 0x1Eu, 0x80u);
        }
        return 1u;
    }
    if ((flags & 0x20u) == 0u) return 0u;
    sor3_w16(object + 0x68u, 20u);
    const uint32_t other = sor3_r16_address(object + 0x5Eu);
    const uint16_t right = sor3_r16(object + 0x0Eu) & 1u;
    const bool before = right != (sor3_r16(other + 0x0Eu) & 1u);
    frame(object, before ? 8u : 0x0Au);
    sor3_w16(object, before ? 0x1Au : 0x1Cu);
    if (before) sor3_w16(object + 0x6Au, 0u);
    sor3_w8(object + 0x99u, 0u);
    const uint16_t kind = sor3_r16(object + 0x0Cu);
    const uint32_t place = (before ? SOR3_ED(k_before) : SOR3_ED(k_behind)) +
                           (uint32_t)(int16_t)(uint16_t)(2u * (right + kind));
    const uint16_t x = (uint16_t)(sor3_r16(other + 0x40u) + sor3_be16(sor3_data(place, 2u)));
    const uint16_t y = (uint16_t)(sor3_r16(other + 0x44u) + 1u);
    if (kind < 0x0Eu) {
        sor3_w16(object + 0x50u, (uint16_t)(sor3_r16(object + 0x50u) + x - sor3_r16(object + 0x40u)));
        sor3_w16(object + 0x54u, (uint16_t)(sor3_r16(object + 0x54u) + y - sor3_r16(object + 0x44u)));
    } else {
        sor3_w16(object + 0x40u, x);
        sor3_w16(object + 0x44u, y);
    }
    return 1u;
}

/* @routine $025148 */
void sor3_thing_cry_25148(uint32_t object) {
    uint32_t sound;
    switch (sor3_r16(object + 0x0Cu)) {
    case 0x58u:
    case 0x5Eu: sound = 0x1060034Fu; break;
    case 0x5Cu: sound = 0xD00231u; break;
    case 0x62u:
    case 0x64u: sound = 0x1060035Eu; break;
    default: sound = 0xD00221u; break;
    }
    sor3_sound_queue(sound);
}

/* @routine $025226
 * The first of the 13 slots from $FFEB80 on whose box meets the one of an object; +$5A then has
 * bit 5, and bit 6 if the thing is to the left. */
uint32_t sor3_thing_touched_25226(uint32_t object) {
    for (uint32_t thing = 0xFFFFEB80u; thing < 0xFFFFF200u; thing += 0x80u) {
        const uint16_t state = sor3_r16(thing);
        if (state == 0u || (sor3_r8(thing + 0x5Bu) & 0x10u) != 0u) continue;
        if ((sor3_r16(thing + 0x0Cu) != 0x126u || state != 4u) && (sor3_r8(thing + 0x58u) & 0x80u) == 0u) continue;
        if (sor3_near_118f6(object, thing) < 0 || sor3_off_screen(thing)) continue;
        const uint8_t flags = sor3_r8(object + 0x5Au) & 0x9Fu;
        sor3_w8(object + 0x5Au, flags);
        if (!meet(sor3_r16(object + 0x28u), sor3_r16(object + 0x2Au), sor3_r16(thing + 0x28u),
                  sor3_r16(thing + 0x2Au))) continue;
        const bool left = sor3_r16(thing + 0x40u) < sor3_r16(object + 0x40u);
        sor3_w8(object + 0x5Au, flags | (left ? 0x60u : 0x20u));
        return thing;
    }
    return 0u;
}

/* The sound of a blow: a sample's number for a strength below 3, 5, 7 and above. */
SOR3_ADDR(k_blow_sounds, 0x0255AE, 0x02621C, 0x0255AE);

/* @routine $02556E */
void sor3_blow_sound_2556e(uint32_t object, uint16_t before) {
    const uint32_t strength = (before & 0xFF00u) | (sor3_r8(object + 0x34u) & 0x3Fu);
    const uint32_t which = strength < 3u ? 0u : strength < 5u ? 1u : strength < 7u ? 2u : 3u;
    sor3_sound_queue(0xD00200u | *sor3_data(SOR3_ED(k_blow_sounds) + which, 1u));
}

/* @routine $0255C6
 * Whether a blow makes no sound: by whom it is, or whom it hits. */
bool sor3_blow_quiet_255c6(uint32_t object, uint32_t other) {
    if (sor3_kind_34(other)) return true;
    switch (sor3_r16(object + 0x0Cu)) {
    case 0x1Cu:
    case 0xCEu:
    case 0xD0u:
    case 0xDAu:
    case 0xDEu:
    case 0xF6u: return true;
    default: return false;
    }
}

/* @routine $025602 */
bool sor3_blow_reaches_player_25602(uint32_t object) {
    for (uint32_t player = 0xFFDF00u; player <= 0xFFE000u; player += 0x100u) {
        if (sor3_out_of_view_22fe0(object) || sor3_off_screen(player) || sor3_r16(player) >= 0x58u) continue;
        const uint16_t left = sor3_r16(object + 0x20u);
        if (left != 0u &&
            meet(left, sor3_r16(object + 0x22u), sor3_r16(player + 0x28u), sor3_r16(player + 0x2Au)) &&
            meet(sor3_r16(object + 0x24u), sor3_r16(object + 0x26u), sor3_r16(player + 0x2Cu),
                 sor3_r16(player + 0x2Eu))) return true;
    }
    return false;
}

/* @routine $026328
 * @routine JP $026F7E
 * Let go of, it flies off; only one of kind $16 that still holds it keeps it. */
void sor3_foe_thrown_26328(uint32_t object) {
    const uint32_t other = sor3_r16_address(object + 0x60u);
    if (sor3_r16(other + 0x0Cu) == 0x16u && (sor3_r8(other + 0x58u) & 0x20u) != 0u) return;
    sor3_let_go_22f30(object);
    frame(object, 0x14u);
    sor3_w16(object, 0x0Au);
    sor3_w16(object + 0x8Cu, 2u);
    sor3_w32(object + 0x4Cu, 0xFFFE0000u);
    add32(object + 0x40u, sor3_r32(object + 0x38u));
    sor3_w32(object + 0x38u, 0u);
}
