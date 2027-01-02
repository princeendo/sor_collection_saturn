/* Things that fall and blink, what an object holds, and three states of a boss. +$0A is an
 * object's first tile with its flags, +$0E its frame (bit 0: looks right), +$3C its height,
 * +$40 and +$44 its place, +$48 to +$54 speeds. */
#include <string.h>

#include "sor3_b008.h"

enum { STAGE = 0xFFFB04, PART = 0xFFFB02 }; /* read together: the part in the high word */

/* What the speed gains in a frame, in 1/65536: going up and coming down. */
enum { GAIN_UP = 232 << 8, GAIN_DOWN = 3 << 15 };

/* @routine $0120E4
 * A thing that falls and bounces for a time, blinking. When the time is over its slot is free,
 * and in stage 5's first part its mark is set and the caller is left too. */
unsigned sor3_thing_fall_120e4(uint32_t object) {
    const uint16_t left = (uint16_t)(sor3_r16(object + 0x68u) - 1u);
    sor3_w16(object + 0x68u, left);
    if (left != 0u) {
        sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) ^ 0x10u);
        const uint32_t speed = sor3_r32(object + 0x4Cu);
        const uint32_t now = speed + ((speed & 0x80000000u) != 0u ? GAIN_UP : GAIN_DOWN);
        const uint32_t height = sor3_r32(object + 0x3Cu) + now;
        const bool ground = (height & 0x80000000u) == 0u;
        sor3_w32(object + 0x4Cu, ground ? 0xFFFC0000u : now);
        sor3_w32(object + 0x3Cu, ground ? 0u : height);
        sor3_w32(object + 0x50u, sor3_r32(object + 0x48u));
        return 0u;
    }
    sor3_w16(object, 0u);
    sor3_w8(object + 0x1Eu, 0u);
    if (sor3_r16(STAGE) != 5u || sor3_r16(PART) != 0u) return 0u;
    sor3_w8(0xFFF5A0u + (uint32_t)(int32_t)(int16_t)sor3_r16(object + 0x7Eu), 0xFFu);
    return 1u;
}

/* @routine $0121F4
 * Blink for a time, then leave the game. */
void sor3_thing_blink_121f4(uint32_t object) {
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) ^ 0x10u);
    const uint16_t left = (uint16_t)(sor3_r16(object + 0x68u) - 1u);
    sor3_w16(object + 0x68u, left);
    if (left != 0u) return;
    sor3_w16(object, 0u);
    sor3_w8(object + 0x1Eu, 0u);
}

/* The colours and the priority of a piece by its kind, from $6A on. */
SOR3_ADDR(k_piece_looks, 0x0122AE, 0x0123CE, 0x0122AE);

/* @routine $012240
 * Make a piece of something broken ready. */
void sor3_piece_start_12240(uint32_t object) {
    const uint32_t where = sor3_r32(PART);
    const uint16_t tile = where == 2u ? 0x146u : 0x7C0u;
    const uint16_t kind = sor3_r16(object + 0x0Cu);
    const uint16_t look = *sor3_data(SOR3_ED(k_piece_looks) + ((kind - 0x6Au) & 0xFFFFu) / 2u, 1u);
    sor3_w16(object + 0x0Au, (uint16_t)(tile | look << 12));
    sor3_w16(object + 0x10u, 0xFFFFu);
    sor3_w8(object + 0x1Eu, where == 5u ? 0x1Cu : 0x14u);
    sor3_w8(object + 0x5Au, 8u);
    sor3_w8(object + 0x5Bu, sor3_r8(object + 0x5Bu) & 0x7Eu);
}

/* Per kind the distance to its frames' places for what it holds. */
SOR3_ADDR(k_hands, 0x0124A0, 0x0125C0, 0x0124A0);

/* @routine $012496
 * Put the thing that an object holds (+$70) into its hand, as the step of its picture says: 4
 * bytes a step, to the side, up, and the thing's frame (bit 3: behind him; negative: hidden). */
void sor3_held_12496(uint32_t object) {
    if ((sor3_r8(object + 0x5Bu) & 1u) == 0u) return;
    const uint32_t thing = sor3_r16_address(object + 0x70u);
    sor3_w32(thing + 0x40u, sor3_r32(object + 0x40u));
    sor3_w32(thing + 0x44u, sor3_r32(object + 0x44u));

    uint32_t at = SOR3_ED(k_hands) + (uint32_t)(int16_t)sor3_r16(object + 0x0Cu);
    at += (uint32_t)(int16_t)sor3_be16(sor3_data(at, 2u));
    at += (uint32_t)(int16_t)(sor3_r16(object + 0x0Eu) & 0xFFFEu);
    const uint16_t steps = sor3_be16(sor3_data(at, 2u));
    if (steps != 0u) {
        at += (uint32_t)(int16_t)steps + (uint32_t)(int16_t)(uint16_t)(4u * sor3_r16(object + 0x18u));
        const uint8_t *const step = sor3_data(at - 4u, 3u);
        if (step[2] < 0x80u) {
            uint16_t frame = (uint16_t)(2u * step[2]);
            uint32_t aside = (uint32_t)(int8_t)step[0] << 16;
            const uint32_t up = (uint32_t)(int8_t)step[1] << 16;
            if ((sor3_r8(object + 0x0Fu) & 1u) != 0u) {
                aside = 0u - aside;
                frame |= 1u;
            }
            sor3_w32(thing + 0x38u, aside + sor3_r32(object + 0x38u));
            sor3_w32(thing + 0x3Cu, up + sor3_r32(object + 0x3Cu));
            if ((frame & 0x10u) == 0u) {
                sor3_w16(thing + 0x44u, (uint16_t)(sor3_r16(thing + 0x44u) + 1u));
            }
            sor3_w16(thing + 0x0Eu, frame & 0xFFEFu);
            sor3_w8(thing + 0x1Eu, sor3_r8(thing + 0x1Eu) | 0x10u);
            return;
        }
    }
    sor3_w16(thing + 0x3Cu, 0xFFF0u);
    sor3_w8(thing + 0x1Eu, sor3_r8(thing + 0x1Eu) & 0xEFu);
}

/* A boss's numbers by his strength, 0 to 5: 32 bytes for +$E0, and 3 (of 4) for +$C0. */
SOR3_ADDR(k_strengths, 0x0142B2, 0x015104, 0x0142B2);
SOR3_ADDR(k_forces, 0x014372, 0x0151C4, 0x014372);

/* @routine $014202
 * Make a boss ready. */
void sor3_foe_start_14202(uint32_t object) {
    uint32_t strength = sor3_r8(object + 0xDFu);
    if (strength > 5u) strength = 5u;
    const uint8_t *const numbers = sor3_data(SOR3_ED(k_strengths) + 32u * strength, 32u);
    for (uint32_t i = 0u; i < 32u; i++) sor3_w8(object + 0xE0u + i, numbers[i]);
    const uint8_t *const force = sor3_data(SOR3_ED(k_forces) + 4u * strength, 3u);
    sor3_w16(object + 0xC0u, sor3_be16(force));
    sor3_w8(object + 0xC2u, force[2]);
    sor3_w16(object + 0xCEu, 0u);
    sor3_w8(object + 0x1Eu, (sor3_r8(object + 0x1Eu) & 0xEFu) | 0x80u);
    sor3_w16(object + 0x30u, 4u);
    sor3_w8(object + 0x5Au, sor3_r8(object + 0x5Au) & 0xF7u);
    sor3_w8(object + 0xDEu, sor3_r8(object + 0xDEu) | 0x10u);
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) & 0x7Fu);
    memset(&g_wram[0xACFC], 0, 0x3104u); /* his own block, up to the players' slots */
    sor3_w8(0xFFF800, 0xFFu);
    sor3_w8(object + 0xCDu, 2u);
    sor3_w16(object + 0xC4u, 360u);
    sor3_w32(0xFFF720, 0x4F400082u);
    sor3_w16(object, 0x6Au);
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | 2u);
    sor3_w16(object + 0x0Au, 0x247Au);
}

/* @routine $014AF8 */
void sor3_foe_walk_14af8(uint32_t object) {
    sor3_w16(object + 0xCEu, 0u);
    sor3_w16(object + 0xD0u, 0u);
    sor3_w16(object + 0x0Eu, sor3_r16(object + 0x0Eu) & 1u);
    sor3_w16(object + 0x0Au, 0x247Au);
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) | 0x80u);
    sor3_w16(object, 2u);
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) | 0x80u);
    sor3_w8(object + 0xC6u, 0u);
    sor3_w16(object + 0x3Cu, 0u);
}

/* @routine $014D5C
 * Fly up and down; on the ground again the next state. */
void sor3_foe_fly_14d5c(uint32_t object) {
    sor3_w16(object + 0x38u, 0u);
    sor3_w32(object + 0x50u, sor3_r32(object + 0x48u));
    const uint32_t speed = sor3_r32(object + 0x4Cu);
    sor3_w32(object + 0x4Cu, speed + 0x4000u);
    const uint32_t height = sor3_r32(object + 0x3Cu) + speed;
    sor3_w32(object + 0x3Cu, height);
    if ((height & 0x80000000u) != 0u) return;
    sor3_w8(object + 0x72u, 0x14u);
    sor3_w8(object + 0x73u, 0x12u);
    sor3_w16(object, 0x20u);
}
