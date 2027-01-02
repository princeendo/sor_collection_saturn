/* States of several kinds of enemy: a ride and a jump off it, holds, copies. +$0E is an object's
 * frame (bit 0: looks right), +$1E bit 0: its picture's steps are through, +$3C its height, +$40
 * and +$44 its place, +$48 to +$54 its speeds, +$58 flags of a hold, +$5E whom it holds. */
#include "sor3_b031.h"

#include "sor3_b002.h"
#include "sor3_b004.h"
#include "sor3_b013.h"
#include "sor3_b014.h"
#include "sor3_b015.h"

enum { CAMERA_X = 0xFFF710 };

static void frame(uint32_t object, uint16_t which) {
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | which);
}

static void add16(uint32_t at, uint16_t by) {
    sor3_w16(at, (uint16_t)(sor3_r16(at) + by));
}

/* Keep the bits `keep` and set the bits `on`. */
static void flags(uint32_t at, uint8_t keep, uint8_t on) {
    sor3_w8(at, (uint8_t)((sor3_r8(at) & keep) | on));
}

/* A frame in the air, $4000 faster down each time; true when it is on the ground. */
static bool lands(uint32_t object) {
    const uint32_t speed = sor3_r32(object + 0x4Cu), next = speed + (16u << 10);
    sor3_w32(object + 0x3Cu, sor3_r32(object + 0x3Cu) + speed);
    sor3_w32(object + 0x4Cu, next);
    return (next & 0x80000000u) == 0u;
}

/* How much higher it sits than what carries it. */
SOR3_VALUE(uint16_t, k_seat, 8, 16, 8);

/* @routine $02653A
 * @routine JP $027186
 * It rides on the thing in the slot at $FFED00, and jumps off in the middle of the picture. */
void sor3_foe_rides_2653a(uint32_t object) {
    enum { CARRIER = 0xFFED00, RIDERS = 0xFF8816 };
    if (sor3_r16(object + 0xCEu) == 0u) {
        const uint16_t x = (uint16_t)(sor3_r16(object + 0x40u) - sor3_r16(CAMERA_X));
        if (x >= 0x90u || x < 0x58u) {
            const uint32_t seat = ((object - 0xE100u) & 0xFFFFu) / 16u + 8u;
            const uint32_t at = sor3_r32(CARRIER + 2u) - (seat << 16 | 0xFFFFu);
            const uint32_t down = sor3_r32(CARRIER + 6u);
            sor3_w32(object + 0x02u, at);
            sor3_w32(object + 0x06u, down);
            sor3_w32(object + 0x40u, at + ((uint32_t)sor3_r16(CAMERA_X) << 16));
            sor3_w32(object + 0x44u, down - ((uint32_t)SOR3_ED(k_seat) << 16));
            return;
        }
        sor3_w8(RIDERS, (uint8_t)(sor3_r8(RIDERS) - 1u));
        sor3_w16(object + 0xCEu, 1u);
        sor3_w32(object + 0x4Cu, 0xFFFA0000u);
        frame(object, 4u);
        sor3_sound_queue(0xA00216u);
    }
    sor3_w32(object + 0x54u, 40u << 10);
    if (!lands(object)) return;
    flags(object + 0x5Au, 0xFFu, 8u);
    if ((sor3_r16(object + 0x3Cu) & 0x8000u) != 0u) return;
    sor3_sound_queue(0x8200342u);
    sor3_w32(object + 0x54u, 0u);
    sor3_w32(object + 0x3Cu, 0u);
    flags(object + 0x5Au, 0x7Fu, 0u);
    flags(object + 0xDEu, 0xFEu, 0u);
    flags(object + 0x6Fu, 0xFBu, 0u);
    flags(object + 0x58u, 0xFFu, 0x80u);
    frame(object, 2u);
    sor3_w16(object, 2u);
}

SOR3_VALUE(uint32_t, k_thrown, 0x77F036C, 0xDF0212, 0x77F036C);

/* @routine $026C5C
 * @routine JP $0277E6
 * Held up by the one at +$A2, who steps on twice, and when he is low enough thrown away. */
void sor3_foe_thrown_far_26c5c(uint32_t object) {
    const uint32_t other = sor3_r16_address(object + 0xA2u);
    if (sor3_r16(object + 0xC0u) == 0u) {
        if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) return;
        add16(other + 0x48u, 1u);
        sor3_w16(object + 0xC0u, 1u);
        frame(object, 2u);
        return;
    }
    if (sor3_r16(other + 0x3Cu) < 0xFF86u) return;
    add16(other + 0x48u, 1u);
    sor3_w8(object + 0x6Cu, 0u);
    sor3_sound_queue(SOR3_ED(k_thrown));
    flags(other + 0x58u, 0xDFu, 0u);
    flags(object + 0x58u, 0x2Fu, 0u);
    sor3_w16(object + 0x0Eu, 0x14u);
    sor3_w8(object + 0x59u, 30u);
    sor3_w8(object + 0x6Fu, 0u);
    sor3_w16(object, 0x0Au);
    add16(object + 0x40u, 0x80u);
    add16(object + 0x02u, 0x80u);
    sor3_w32(object + 0x38u, 0u);
    sor3_w16(object + 0x8Cu, 2u);
    sor3_w32(object + 0x4Cu, 0xFFF8C400u);
}

/* @routine $026D1C
 * @routine JP $027896
 * The sound of steps, in the USA and Europe only while it moves. */
void sor3_steps_sound_26d1c(uint32_t object, uint16_t frames) {
    if (sor3_edition != SOR3_JP) {
        frames = 10u;
        if (sor3_r32(object + 0x50u) == 0u) {
            sor3_w16(object + 0xA0u, 0u);
            return;
        }
    }
    const uint16_t left = sor3_r16(object + 0xA0u);
    sor3_w16(object + 0xA0u, left != 0u ? (uint16_t)(left - 1u) : frames);
    if (left == 0u) sor3_sound_queue(0x3F035Cu);
}

/* @routine $026D44
 * @routine JP $0278B0
 * It flies and slows down, and bounces off the ground. */
void sor3_foe_bounces_26d44(uint32_t object) {
    const bool japan = sor3_edition == SOR3_JP;
    const uint16_t less = sor3_r16(object + 0x8Cu);
    add16(object + 0x50u, (sor3_r8(object + 0x0Fu) & 1u) != 0u ? (uint16_t)(0u - less) : less);
    if (!lands(object) || (sor3_r16(object + 0x3Cu) & 0x8000u) != 0u) return;
    if (!japan) {
        sor3_sound_queue(0xDF0212u);
        sor3_w8(0xFF881Du, 1u);
        sor3_w8(object + 0x59u, 3u);
    }
    flags(object + 0x6Fu, 0x7Fu, 4u);
    sor3_w16(object, 6u);
    sor3_sound_queue(0x106F0346u);
    sor3_w8(object + 0x58u, 8u);
    sor3_w16(object + 0x62u, 0x1509u);
    sor3_w16(object + 0x8Cu, japan ? (uint16_t)((int16_t)less >> 1) : 2u);
    sor3_w32(object + 0x4Cu, japan ? 0xFFFE4000u : 0xFFFE0000u);
    sor3_w32(object + 0x3Cu, 0xFFFFFFFFu);
    sor3_w32(object + 0x54u, 0u);
    frame(object, 0x16u);
}

/* @routine $026DEC
 * $026E1C for the first player: whether he cannot be fought now. */
bool sor3_first_away_26dec(void) {
    const uint16_t state = sor3_r16(0xFFDF00);
    const bool out = state == 0u || (state >= 6u && ((int16_t)state <= 0x0A || (int16_t)state >= 0x58));
    return out || sor3_r16(0xFFDF5C) != 0u;
}

/* @routine $027526
 * When its time is up it throws the one it holds; if the hold is broken, it is free again. */
void sor3_foe_lets_fly_27526(uint32_t object) {
    frame(object, 0x48u);
    const uint16_t left = (uint16_t)(sor3_r16(object + 0xD0u) - 1u);
    sor3_w16(object + 0xD0u, left);
    if (left != 0u) return;
    const uint32_t other = sor3_r16_address(object + 0x5Eu);
    const bool holds = (sor3_r8(object + 0x58u) & 0x20u) != 0u;
    flags(object + 0x58u, 0xDFu, 0u);
    bool held = false;
    if (holds) {
        held = (sor3_r8(other + 0x58u) & 0x10u) != 0u;
        flags(other + 0x58u, 0xEFu, 0u);
    }
    if (!held) {
        flags(object + 0x58u, 0x4Fu, 0x80u);
        sor3_w16(object + 0xCEu, 0u);
        frame(object, 0u);
        sor3_w16(object, 2u);
        return;
    }
    flags(object + 0xDEu, 0xFFu, 1u);
    flags(object + 0x58u, 0x7Fu, 0u);
    flags(other + 0x6Fu, 0xFFu, 0x80u);
    flags(other + 0x58u, 0x7Fu, 0u);
    sor3_w16(object, 0x20u);
    sor3_sound_queue(0xA80216u);
}

/* The most that it gains, for each strength from 0 to 9. */
SOR3_ADDR_ALL(k_most, 0x027820);

/* @routine $02777A */
void sor3_foe_start_2777a(uint32_t object) {
    sor3_w32(object + 0xC0u, 0u);
    sor3_w32(object + 0xC4u, 0u);
    sor3_w8(object + 0xCBu, 0u);
    flags(object + 0xDEu, 0xFEu, 0u);
    flags(object + 0x58u, 0xFFu, 0x80u);
    sor3_w16(object + 0x10u, 0xFFFFu);
    flags(object + 0x1Eu, 0xFFu, 0x10u);
    const bool second = sor3_r16(object + 0xCEu) == 1u;
    sor3_w16(object + 0xCEu, 0u);
    sor3_w8(object + 0xCAu, second);
    sor3_w16(object, 2u);
    frame(object, 0x42u);
    if (!second) {
        sor3_w32(object + 0x48u, 0xFFFF0000u);
        sor3_w16(object + 0x6Cu, 0x404u);
    }
    sor3_w16(object + 0x30u, 8u);
    sor3_face_middle_225b4(object);
    sor3_w16(object + 0xC8u, sor3_r16(object + 0x0Eu));
    const uint8_t strength = sor3_r8(object + 0xDFu);
    sor3_w8(object + 0xFFu, *sor3_data(k_most + (strength > 9u ? 9u : strength), 1u));
}

/* @routine $027A0A */
void sor3_foe_runs_27a0a(uint32_t object) {
    sor3_speed_up(object);
    if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) return;
    flags(object + 0xDEu, 0xFFu, 1u);
    sor3_w16(object, 0x0Eu);
    frame(object, 0x42u);
}

/* @routine $0285AC
 * @routine JP $029AC6
 * Its other part goes with it, but for the last step of its picture. */
void sor3_part_held_285ac(uint32_t object) {
    const bool japan = sor3_edition == SOR3_JP;
    if (!japan) flags(object + 0x58u, 0x7Fu, 0u);
    if ((sor3_r8(object + 0x1Eu) & 1u) != 0u) {
        if (!japan) flags(object + 0x58u, 0xFFu, 0x80u);
        sor3_w16(object, 0x1Eu);
        frame(object, 8u);
    } else if (sor3_r16(object + 0x1Au) == 2u) {
        return;
    }
    sor3_part_throw(object);
}

/* @routine $028CF4
 * Which of 8 ways to step for a fight with another; 4 if he cannot be fought. */
uint16_t sor3_step_to_28cf4(uint32_t object, uint32_t other) {
    sor3_seen_t seen = {0};
    if (!sor3_look_fighter_28d5c(object, other, &seen)) return 4u;
    const bool right = (seen.way & 1u) != 0u;
    if (seen.y <= 2u) return right ? 2u : 6u;
    if ((seen.way & 2u) != 0u) return seen.x <= 0x10u ? 4u : right ? 3u : 5u;
    return seen.x <= 0x10u ? 0u : right ? 1u : 7u;
}

/* @routine $028DE0
 * The nearest other enemy of a kind in the picture. Leaves at $FFF580 for each how far he is, both
 * ways together, and who. */
uint32_t sor3_nearest_of_28de0(uint32_t object, uint16_t kind) {
    enum { FOUND = 0xFFF580 };
    for (uint32_t i = 0u; i < 24u; i += 4u) sor3_w32(FOUND + i, 0xFFFFFFFFu);
    uint32_t to = FOUND, nearest = 0xFFFFE100u;
    uint16_t least = 0xFFFFu;
    for (uint32_t foe = 0xFFFFE100u; foe < 0xFFFFE700u; foe += 0x100u) {
        if ((uint16_t)foe == (uint16_t)object || sor3_r16(foe) == 0u) continue;
        if (sor3_out_of_view_22fe0(foe) || sor3_r16(foe + 0x0Cu) != kind) continue;
        uint16_t x = (uint16_t)(sor3_r16(foe + 0x40u) - sor3_r16(object + 0x40u));
        uint16_t y = (uint16_t)((sor3_r16(foe + 0x44u) & 0x1FFu) - sor3_r16(object + 0x44u));
        if ((x & 0x8000u) != 0u) x = (uint16_t)(0u - x);
        if ((y & 0x8000u) != 0u) y = (uint16_t)(0u - y);
        const uint16_t apart = (uint16_t)(x + y);
        sor3_w16(to, apart);
        sor3_w16(to + 2u, (uint16_t)foe);
        to += 4u;
        if (apart < least) {
            least = apart;
            nearest = foe;
        }
    }
    return to == FOUND ? 0u : nearest;
}

/* For each of 8 ways, whether down and to the side it goes on, back or not at all. */
SOR3_ADDR(k_ways, 0x02961C, 0x02AA5E, 0x02961C);

static uint32_t step(int8_t way, uint32_t speed) {
    return way == 0 ? 0u : way > 0 ? speed : 0u - speed;
}

/* @routine $0295B8
 * Off the way +$D2 at the speed +$D6, in three of 16 cases at twice that. */
void sor3_foe_darts_295b8(uint32_t object) {
    const uint32_t speed = (uint32_t)((int32_t)((uint32_t)sor3_r16(object + 0xD6u) << 16) >> 4);
    const uint8_t *way = sor3_data(SOR3_ED(k_ways) + 2u * (sor3_r16(object + 0xD2u) & 7u), 2u);
    const uint32_t down = step((int8_t)way[0], speed), side = step((int8_t)way[1], speed);
    sor3_w16(object + 0x10u, 0xFFFFu);
    const bool fast = (sor3_random() & 0xFFFFu) < 3u << 12;
    frame(object, fast ? 4u : 2u);
    sor3_w16(object + 0xCEu, fast ? 10u : 9u);
    sor3_w32(object + 0x90u, fast ? 0xFFFB0000u : 0xFFFD0000u);
    sor3_w32(object + 0x4Cu, fast ? 2u * down : down);
    sor3_w32(object + 0x48u, fast ? 2u * side : side);
}

/* @routine $02C580
 * @routine $02C924
 * $02C148, and the copy lets go of what +$5B bit 0 says. */
void sor3_copy_start_2c580(uint32_t object, uint32_t copy) {
    sor3_shadow_start_2c148(object, copy);
    flags(copy + 0x5Bu, 0xFEu, 0u);
}
