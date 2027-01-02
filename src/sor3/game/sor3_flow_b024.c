/* Which buttons do what, by the players' setting, and states of the players in which they fall,
 * land, throw and leap. */
#include "sor3_b004.h"
#include "sor3_b005.h"
#include "sor3_b024.h"

static void clear_bits(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) & (uint8_t)~bits); }
static void set_bits(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) | bits); }

/* Another picture or movement; bit 0, the side the player looks to, stays. */
static void show(uint32_t object, uint16_t frame) {
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | frame);
}

/* A sound of the kind `bank`, its low byte by the player's character. */
static void voice(uint32_t object, uint32_t bank, uint32_t table) {
    const uint32_t kind = (uint32_t)sor3_r16(object + 0x0Cu) >> 1;
    sor3_sound_queue(bank | sor3_data(table + kind, 1u)[0]);
}

/* A, B and C, each the next one's. */
static uint16_t turned(uint16_t buttons) {
    return (uint16_t)((buttons >> 1 & 0x3030u) | (buttons & 0x1010u) << 2);
}

/* @routine JP $008A4C
 * The buttons A, B and C by the settings $FFFB16 and $FFFB18: not 0 turns them one place, 2 two. */
uint32_t sor3_jp_pad_choice_008a4c(uint32_t object, uint32_t pads) {
    sor3_player_e0d0(object);
    uint16_t choice = sor3_r16(0xFFFB16);
    if ((pads >> 29 & 1u) != 0u) {
        const uint16_t both = sor3_r16(0xFFFB18);
        choice = both >= 12u ? 4u : both >= 6u ? 2u : 0u;
    }
    if (choice == 0u) return pads;
    uint16_t buttons = turned((uint16_t)pads);
    if (choice == 2u) buttons = turned(buttons);
    return (pads & ~(uint32_t)0x7070u) | buttons;
}

/* For each choice the bits that the buttons A, C and B become. */
SOR3_ADDR_ALL(k_pad_choices_007c92, 0x007D20);

/* @routine $007C92
 * The buttons A, B and C by the setting $FFFB16, not for a pad of six buttons. */
uint32_t sor3_pad_choice_007c92(uint32_t object, uint32_t pads) {
    sor3_player_e0d0(object);
    const bool first = (object & 0xFFFFu) == (0xFFDF00u & 0xFFFFu);
    if (sor3_r8(first ? 0xFFFF32 : 0xFFFF33) != 0u) return pads;
    uint16_t choice = sor3_r16(0xFFFB16) >> 1;
    if ((pads >> 29 & 1u) != 0u) choice /= 6u;
    const uint32_t place = (uint32_t)(int32_t)(int16_t)(uint16_t)(3u * choice);
    const uint8_t *const bits = sor3_data(k_pad_choices_007c92 + place, 3u);
    uint32_t buttons = 0u;
    for (uint32_t i = 0u; i < 3u; i++) {
        if ((pads & 0x0040u >> i) != 0u) buttons |= 1u << (bits[i] & 31u);
        if ((pads & 0x4000u >> i) != 0u) buttons |= 1u << ((bits[i] + 8u) & 31u);
    }
    return (pads & ~(uint32_t)0x7070u) | (buttons & 0xFFFFu);
}

/* How much faster each frame: a fall lasts as long at 50 frames a second. */
SOR3_VALUE(uint16_t, k_fall_b024, 4u << 12, 4u << 12, 0x4CCCu);

/* A step of a fall. True when the player comes to the ground. */
static bool fall(uint32_t object) {
    const uint32_t speed = sor3_r32(object + 0x4Cu);
    const uint32_t height = sor3_r32(object + 0x3Cu) + speed;
    const uint32_t next = speed + SOR3_ED(k_fall_b024);
    sor3_w32(object + 0x3Cu, height);
    sor3_w32(object + 0x4Cu, next);
    if (((next | height) & 0x80000000u) != 0u) return false;
    sor3_sound_queue(0x342u);
    set_bits(object + 0x6Fu, 0x04u);
    show(object, 0x1Eu);
    sor3_w32(object + 0x3Cu, 0u);
    return true;
}

/* On the ground: stand when that picture has ended. */
static void stand_up(uint32_t object) {
    if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) return;
    show(object, 0u);
    sor3_w16(object, 2u);
    clear_bits(object + 0x6Fu, 0x04u);
    set_bits(object + 0x58u, 0x80u);
}

/* @routine $00958C
 * A player falls, lies when he comes to the ground, and stands when that picture has ended. */
void sor3_player_00958c(uint32_t object) {
    clear_bits(object + 0x58u, 0x80u);
    if ((sor3_r8(object + 0x6Fu) & 0x04u) == 0u) {
        sor3_w32(object + 0x54u, sor3_r32(object + 0x54u) - (3u << 14));
        if (fall(object)) sor3_w32(object + 0x54u, 0u);
        return;
    }
    stand_up(object);
}

/* @routine $00960E
 * As $00958C, with bit 5 of +$5B set, and without the pull to the front. */
void sor3_player_00960e(uint32_t object) {
    clear_bits(object + 0x58u, 0x80u);
    set_bits(object + 0x5Bu, 0x20u);
    if ((sor3_r8(object + 0x6Fu) & 0x04u) == 0u) {
        if (fall(object)) sor3_w32(object + 0x50u, 0u);
        return;
    }
    stand_up(object);
}

/* @routine $00C256
 * A player thrown to the ground: by the step of the picture (+$18) he hangs, rises or falls. When
 * he lands or the picture ends it costs 16 of his life. */
void sor3_player_00c256(uint32_t object) {
    if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) {
        const uint16_t step = sor3_r16(object + 0x18u);
        if (step >= 3u) {
            sor3_w32(object + 0x4Cu, 0u);
            return;
        }
        const uint32_t speed = sor3_r32(object + 0x4Cu) + (step == 2u ? 0xFFFF7800u : 0x00002000u);
        const uint32_t height = sor3_r32(object + 0x3Cu) + speed;
        sor3_w32(object + 0x4Cu, speed);
        sor3_w32(object + 0x3Cu, height);
        if (step == 2u) {
            if (sor3_r16(object + 0x16u) == 1u) sor3_w32(object + 0x4Cu, 0u);
            return;
        }
        if (height >> 31 != 0u) return;
    }
    sor3_sound_queue(0x346u);
    sor3_w32(object + 0x3Cu, 0u);
    sor3_w16(object + 0x8Cu, 0u);
    sor3_w8(object + 0x6Fu, 0u);
    sor3_w8(object + 0x5Au, 0u);
    sor3_w8(object + 0x58u, 0u);
    const uint8_t life = sor3_r8(object + 0x6Cu);
    sor3_w8(object + 0x6Cu, (uint8_t)(life - 16u));
    show(object, 0x16u);
    sor3_w16(object, (int8_t)life > 16 ? 0x0Au : 6u);
}

/* By the character of the one who is held: where his words are in the thrower's. */
SOR3_ADDR(k_held_00cd00, 0x00CCFA, 0x00CA64, 0x00CCFA);
SOR3_ADDR(k_voices_00cd00, 0x00CD4A, 0x00CAB4, 0x00CD4A);

/* @routine $00CD00
 * Begin a throw: `table` has, for each character and each one he holds (+$70), a movement and a
 * state. Returns 0 if there is none, else 2: the two callers are done. */
unsigned sor3_throw_00cd00(uint32_t object, uint32_t table) {
    table += (uint32_t)(int32_t)(int16_t)(uint16_t)(sor3_r16(object + 0x0Cu) << 3);
    const uint32_t other = sor3_r16_address(object + 0x70u);
    const uint32_t kind = (uint32_t)(int32_t)(int16_t)sor3_r16(other + 0x0Cu);
    const uint32_t place = (uint32_t)(int32_t)(int16_t)sor3_be16(sor3_data(SOR3_ED(k_held_00cd00) + kind, 2u));
    const uint8_t *const how = sor3_data(table + place, 4u);
    const uint16_t frame = sor3_be16(how);
    if (frame == 0u) return 0u;
    show(object, frame);
    sor3_w16(object, sor3_be16(how + 2));
    voice(object, 0xD00200u, SOR3_ED(k_voices_00cd00));
    return 2u;
}

SOR3_ADDR(k_voices_00cdd0, 0x00CE1C, 0x00CB86, 0x00CE1C);

/* @routine $00CDD0
 * Begin state $28. */
void sor3_player_00cdd0(uint32_t object) {
    show(object, 0x8Au);
    sor3_w16(object, 0x28u);
    sor3_w16(object + 0x4Cu, 0xFFFCu);
    sor3_w32(object + 0x48u, 5u << 16);
    sor3_w16(object + 0x9Cu, 0u);
    sor3_w8(object + 0x9Eu, 0x10u);
    sor3_w8(object + 0x9Fu, 0u);
    voice(object, 0xF00200u, SOR3_ED(k_voices_00cdd0));
}

void sor3_player_leap_00ce24(uint32_t object, uint16_t frame, uint16_t state, uint32_t voices) {
    if (sor3_edition != SOR3_JP) sor3_w8(object + 0xD4u, 0u);
    sor3_w16(object + 0x68u, 0u);
    if (sor3_r16(object + 0x0Cu) == 0x0Au) sor3_w16(object + 0x3Cu, 0xFFF0u);
    sor3_w16(object + 0xC2u, 0u);
    sor3_w32(object + 0x4Cu, 0xFFFC0000u);
    show(object, frame);
    sor3_w16(object, state);
    voice(object, 0xF00200u, voices);
}

SOR3_ADDR(k_voices_00ce24, 0x00CE72, 0x00CBD8, 0x00CE72);

/* @routine $00CE24
 * Begin state $40, a leap. */
void sor3_player_00ce24(uint32_t object) {
    sor3_player_leap_00ce24(object, 0x8Cu, 0x40u, SOR3_ED(k_voices_00ce24));
}
