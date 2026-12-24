/* Batch 48: a stack of five parts, of which the lower four rise to the top one, and the police car's blow at everybody. */
#include "sor1_game.h"

static void flags_on(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) | bits); }
static void flags_off(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) & (uint8_t)~bits); }

/* Set `bit` of an object's +$31; whether it was set before. */
static bool noted(uint32_t object, uint8_t bit) {
    const uint8_t before = sor1_r8(object + 0x31u);
    sor1_w8(object + 0x31u, before | bit);
    return (before & bit) != 0u;
}

/* Make the five parts, type $54, each 16 above the one before, with a time of $40 for the first and
 * the last and less for each between (+$50). */
static void stack_start(uint32_t object) {
    uint32_t made;
    uint16_t height = (uint16_t)(sor1_r16(object + 0x18u) - 0x12u);
    (void)sor1_aim(object);
    flags_on(object, 0x49u);
    for (uint8_t left = 5u; left-- != 0u;) {
        if (!sor1_enemy_free(&made)) return;
        sor1_w8(made, 0x54u);
        flags_on(made, 0x48u);
        sor1_place_copy(object, made);
        height = (uint16_t)(height - 0x10u);
        sor1_w16(made + 0x18u, height);
        sor1_w8(made + 0x40u, left);
        sor1_w16(made + 0x3Eu, (uint16_t)object);
        sor1_w16(made + 0x30u, 0x100u);
        sor1_w8(made + 0x50u, left != 0u ? (uint8_t)(left * 0x10u) : 0x40u);
    }
    sor1_w16(object + 0x30u, 0x300u);
}

/* State 3: once its target (+$42) is at most 32 pixels to the left, or to the right, the one at +$3E is
 * shown; it ends when the time of the last part is over (bit 1 of +$31). */
static void stack_waits(uint32_t object) {
    const uint32_t other = 0xFF0000u | sor1_r16(object + 0x3Eu);
    if ((sor1_r8(object + 0x31u) & 4u) == 0u) {
        const int16_t x = (int16_t)(uint16_t)(sor1_r16(object + 0x10u) - 0x20u);
        if (x > (int16_t)sor1_r16((0xFF0000u | sor1_r16(object + 0x42u)) + 0x10u)) return;
        (void)noted(object, 4u);
        flags_off(other, 1u);
    }
    if ((sor1_r8(object + 0x31u) & 2u) == 0u) return;
    (void)noted(other, 4u);
    sor1_object_clear(object);
}

/* State 2: when the one at +$3E says so (bit 2 of +$31), a part rises a pixel a call for the time at +$50,
 * then ends; the last one made, at the top, stays where it is and goes to state 4. */
static void part_rises(uint32_t object) {
    const uint32_t stack = 0xFF0000u | sor1_r16(object + 0x3Eu);
    if ((sor1_r8(object + 0x31u) & 8u) == 0u) {
        if ((sor1_r8(stack + 0x31u) & 4u) == 0u) return;
        (void)noted(object, 8u);
        sor1_w16(object + 0x24u, 0xFFFFu);
        sor1_sound_queue(0xCAu);
    }
    const uint8_t left = (uint8_t)(sor1_r8(object + 0x50u) - 1u), last = sor1_r8(object + 0x40u);
    sor1_w8(object + 0x50u, left);
    if (left != 0u) {
        if (last == 0u) return;
        flags_on(object, 0x80u);
        sor1_move_height(object);
        return;
    }
    if (last != 0u) {
        sor1_object_clear(object);
        return;
    }
    (void)noted(stack, 2u);
    flags_off(object, 8u);
    sor1_w16(object + 0x30u, 0x400u);
}

/* @routine $00B3BA
 * A jump to $0101C8: a stack (states 0 and 3) and its parts (1, 2 and 4, which does nothing). */
void sor1_stack(uint32_t object) {
    switch (sor1_r8(object + 0x30u)) {
    case 0u: stack_start(object); break;
    case 1u: sor1_state_next_0(object, 0x026F7Au, 0x6578u); break;
    case 2u: part_rises(object); break;
    case 3u: stack_waits(object); break;
    default: break;
    }
}

/* Whether an object is an enemy that is shown. */
static bool enemy_shown(uint32_t object) {
    const uint8_t type = sor1_r8(object);
    return type != 0u && (sor1_r8(object + 1u) & 1u) == 0u && !sor1_not_enemy(type);
}

static void strike(uint32_t enemy, uint16_t player) {
    sor1_w16(enemy + 0x30u, 0x300u);
    sor1_w16(enemy + 0x3Eu, player);
}

/* @routine $00B3C0
 * A jump to $0100B6: the police car's shots reach the enemies: those in front of the depth
 * $FFFB40, and at the end ($FFFA41) all of them; one in animation 4 or 6 is left out, at the end only when
 * not at its frame 3. Player 2's ($FFFA1C) reach any, but only at the end and one every 5 calls. */
void sor1_car_blow(uint32_t object) {
    if (!noted(object, 1u)) flags_on(object, 1u);
    const bool end = sor1_r8(0xFFFA41u) != 0u;
    if (sor1_r8(0xFFFA1Cu) == 0u) {
        const int16_t depth = (int16_t)sor1_r16(0xFFFB40u);
        if (depth == 0) return;
        for (uint32_t enemy = 0xFFB900u; enemy < 0xFFC900u; enemy += 0x80u) {
            if (!enemy_shown(enemy)) continue;
            const bool lies = (sor1_r8(enemy + 9u) & 0xFDu) == 4u;
            if (end ? lies && sor1_r8(enemy + 0x0Au) != 3u : lies || depth >= (int16_t)sor1_r16(enemy + 0x14u)) continue;
            strike(enemy, 0xB800u);
        }
        if (end) sor1_object_clear(object);
        return;
    }
    if (!noted(object, 4u)) {
        sor1_w16(0xFFFB42u, 0xB900u);
        sor1_w8(0xFFFA42u, 0x30u);
    }
    if (!end) return;
    const uint8_t left = (uint8_t)(sor1_r8(0xFFFA42u) - 1u);
    sor1_w8(0xFFFA42u, left);
    if ((int8_t)left >= 0) return;
    sor1_w8(0xFFFA42u, 4u);
    uint32_t enemy = 0xFF0000u | sor1_r16(0xFFFB42u);
    do {
        const bool shown = enemy_shown(enemy);
        if (shown) strike(enemy, 0xB880u);
        enemy += 0x80u;
        if (shown) {
            sor1_w16(0xFFFB42u, (uint16_t)enemy);
            return;
        }
    } while (enemy < 0xFFC900u);
    sor1_object_clear(object);
}
