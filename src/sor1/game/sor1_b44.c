/* Batch 44: the last stage: the boss who talks from his chair, and the things thrown there. */
#include "sor1_game.h"

/* $FFFA78: bit 0, the text is over; bit 1, it may begin; bits 4 to 7, the answer. $FFFA72: bits 1 and 3, how
 * far the talk is. */
enum { ANSWER = 0xFFFA78, TALK = 0xFFFA72, ANIMATIONS = 0x03468A };

static void set_state(uint32_t object, uint8_t state) { sor1_w8(object + 0x30u, state); }
static void flags_on(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) | bits); }
static void flags_off(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) & (uint8_t)~bits); }

/* Count the word at `at` down; true at 0. */
static bool counted(uint32_t at) {
    const uint16_t left = (uint16_t)(sor1_r16(at) - 1u);
    sor1_w16(at, left);
    return left == 0u;
}

/* Whether the text is over; its bit is cleared. */
static bool text_over(void) {
    const uint8_t answer = sor1_r8(ANSWER);
    sor1_w8(ANSWER, answer & 0xFEu);
    return (answer & 1u) != 0u;
}

/* Make an object of kind `type` in `group` where `object` is. */
static uint32_t make_here(uint32_t object, uint32_t group, uint8_t type) {
    uint32_t made;
    (void)sor1_object_find(group, 0u, &made);
    sor1_w8(made, type);
    for (uint32_t at = 0x10u; at <= 0x18u; at += 4u) sor1_w32(made + at, sor1_r32(object + at));
    return made;
}

/* Animation `offset` from its first frame, by way of `state`; state `next` (+$5A) comes after. */
static void pose_to(uint32_t object, uint8_t state, uint8_t next) {
    sor1_w8(object + 0x5Au, next);
    set_state(object, state);
}

/* The text's time, and state $E, which speaks until it is up. */
static void speak(uint32_t object, uint8_t next) {
    sor1_text_time(object);
    pose_to(object, 0x0Eu, next);
}

static void pose(uint32_t object, uint16_t offset) { sor1_tile_animation(object, 0x2130u, offset); }

static void pose_shown(uint32_t object, uint16_t offset) {
    pose(object, offset);
    flags_on(object, 4u);
    sor1_w8(object + 0x30u, sor1_r8(object + 0x30u) + 1u);
}

static void pose_done(uint32_t object) {
    flags_off(object, 4u);
    set_state(object, sor1_r8(object + 0x5Au));
}

/* State 0: his chair's two parts, kinds $34 and $38 (their addresses to +$50 and +$52). */
static void chair_start(uint32_t object) {
    sor1_w32(object + 4u, ANIMATIONS);
    flags_on(object, 0x40u);
    pose(object, 0x28u);
    const uint32_t part = make_here(object, 1u, 0x34u);
    sor1_w16(object + 0x50u, (uint16_t)part);
    sor1_w16(part + 0x10u, (uint16_t)(sor1_r16(part + 0x10u) - 8u));
    const uint32_t other = make_here(object, 1u, 0x38u);
    sor1_w16(object + 0x52u, (uint16_t)other);
    sor1_w16(other + 0x10u, (uint16_t)(sor1_r16(other + 0x10u) + 8u));
    sor1_w16(other + 0x14u, (uint16_t)(sor1_r16(other + 0x14u) + 8u));
    sor1_w16(object + 0x18u, (uint16_t)(sor1_r16(object + 0x18u) - 0x28u));
    set_state(object, 1u);
}

/* State 6, when the talk is at its end: he gets up. An object of kind $35 takes his place. */
static void chair_leave(uint32_t object) {
    sor1_w8(0xFFFA53u, 0u);
    const uint32_t made = make_here(object, 1u, 0x35u);
    sor1_w16(made + 0x18u, (uint16_t)(sor1_r16(made + 0x18u) + 0x28u));
    sor1_object_clear(0xFF0000u | sor1_r16(object + 0x50u));
    sor1_object_clear(object);
}

/* @routine $00B37E
 * A jump to $012B5C: the boss in his chair. States 1 to 9 and $17 lead the talk by the answers;
 * they go by way of $C and $D (a time), $E and $F (a text's time), $10 and $11 (a text's end) or
 * $12 to $14 (two frames) to the state at +$5A. The original's table of answers in state 3
 * has places for 1 to 3 only, and the one of states for 0 to $17. */
void sor1_boss_chair(uint32_t object) {
    const uint8_t state = sor1_r8(object + 0x30u);
    switch (state) {
    case 0x00u: chair_start(object); break;
    case 0x01u:
        if (!text_over()) return;
        sor1_w16(object + 0x54u, 0x3Cu);
        pose_to(object, 0x0Cu, 2u);
        break;
    case 0x02u:
        sor1_w8(ANSWER, sor1_r8(ANSWER) | 2u);
        speak(object, 3u);
        break;
    case 0x03u: {
        if (!text_over()) return;
        const uint8_t answer = sor1_r8(ANSWER) >> 4;
        if (answer == 1u) {
            speak(object, 7u);
            return;
        }
        speak(object, answer == 2u ? 0x0Au : 4u);
        sor1_w16(object + 0x56u, 4u);
        break;
    }
    case 0x04u: {
        const uint32_t part = 0xFF0000u | sor1_r16(object + 0x52u);
        sor1_w8(object + 0x58u, 0u);
        if (sor1_r8(part) == 0x38u) set_state(part, 3u);
        pose_to(object, 0x12u, 5u);
        break;
    }
    case 0x05u:
        if ((sor1_r8(TALK) & 2u) != 0u) pose_to(object, 0x12u, 6u);
        break;
    case 0x06u:
        if ((sor1_r8(TALK) & 8u) != 0u) chair_leave(object);
        break;
    case 0x07u:
        sor1_w16(object + 0x56u, 0x0Au);
        set_state(object, 0x15u);
        break;
    case 0x08u: speak(object, 9u); break;
    case 0x09u: {
        if (!text_over()) return;
        const uint8_t answer = sor1_r8(ANSWER) & 0xF0u;
        sor1_w8(ANSWER, answer);
        speak(object, answer == 0x20u ? 0x0Au : 0x17u);
        if (answer == 0x20u) sor1_w16(object + 0x56u, 4u);
        break;
    }
    case 0x0Au:
        if (!counted(object + 0x56u)) return;
        sor1_w8((0xFF0000u | sor1_r16(object + 0x50u)) + 0x58u, 1u);
        sor1_w16(object + 0x54u, 0x2Au);
        set_state(object, 0x0Bu);
        break;
    case 0x0Bu:
        if (counted(object + 0x54u)) sor1_w8(ANSWER, sor1_r8(ANSWER) | 2u);
        break;
    case 0x0Cu: pose_shown(object, 0x2Au); break;
    case 0x0Du:
        if (!counted(object + 0x54u)) return;
        pose(object, 0x28u);
        pose_done(object);
        break;
    case 0x0Eu: pose_shown(object, 0x28u); break;
    case 0x0Fu:
        if (!counted(object + 0x54u)) return;
        sor1_w8(object + 0x0Au, 0u);
        pose_done(object);
        break;
    case 0x10u: pose_shown(object, 0x2Au); break;
    case 0x11u:
        if (!text_over()) return;
        sor1_w8(object + 0x0Au, 0u);
        pose_done(object);
        break;
    case 0x12u:
        pose_shown(object, 0x2Cu);
        sor1_w16(object + 0x54u, 0x0Au);
        break;
    case 0x13u:
        if (!counted(object + 0x54u)) return;
        sor1_w8(object + 0x0Au, sor1_r8(object + 0x0Au) + 1u);
        sor1_w16(object + 0x54u, 0x14u);
        set_state(object, 0x14u);
        break;
    case 0x14u: {
        if (!counted(object + 0x54u)) return;
        pose(object, 0x28u);
        const uint8_t bit = sor1_r8(object + 0x58u);
        sor1_w8(TALK, sor1_r8(TALK) | (uint8_t)(1u << (bit & 7u)));
        sor1_w8(object + 0x58u, (uint8_t)(bit + 2u));
        pose_done(object);
        break;
    }
    case 0x15u:
        if (!counted(object + 0x56u)) return;
        set_state(0xFF0000u | sor1_r16(object + 0x50u), 4u);
        sor1_w8((0xFF0000u | sor1_r16(object + 0x52u)) + 0x58u, 1u);
        sor1_w16(object + 0x54u, 0x0Au);
        set_state(object, 0x16u);
        break;
    case 0x16u:
        if (!counted(object + 0x54u)) return;
        (void)text_over();
        pose_to(object, 0x10u, 8u);
        break;
    case 0x17u:
        if (text_over()) speak(object, 4u);
        break;
    default: break;
    }
}

/* @routine $00B396
 * A jump to $012FB4: a thing that waits for +$58, falls to the ground in a bow, jumps back up while it
 * falls faster than a pixel a call, and leaves an object of kind $B in its place. */
void sor1_bounce_away(uint32_t object) {
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        flags_on(object, 0x40u);
        sor1_state_next_0(object, 0x06FB5Au, 0u);
        return;
    }
    if (state == 1u) {
        if (sor1_r8(object + 0x58u) == 0u) return;
        sor1_w32(object + 0x1Cu, 0xFFFFF800u);
        sor1_w32(object + 0x20u, 0xA000u);
        sor1_w32(object + 0x24u, 0xFFF90000u);
        sor1_w32(object + 0x62u, 0xC000u);
        set_state(object, 2u);
        sor1_move(object);
        return;
    }
    if (state == 2u) {
        uint16_t ground;
        const uint32_t speed = sor1_r32(object + 0x24u);
        if (sor1_ground_here(object, &ground) == 0u) {
            sor1_w32(object + 0x24u, speed + sor1_r32(object + 0x62u));
            sor1_move(object);
            return;
        }
        sor1_w16(object + 0x18u, ground);
        sor1_w16(object + 0x1Au, 0u);
        if ((int32_t)speed > 0x10000) {
            sor1_w32(object + 0x24u, 0u - (uint32_t)((int32_t)speed >> 1));
            sor1_move(object);
            return;
        }
    }
    (void)make_here(object, 2u, 0x0Bu);
    sor1_object_clear(object);
}

/* @inside $014214
 * A piece that falls and jumps on the floor (height $A0), faster by +$62 each call; past screen depth $80
 * +$20 goes on. True when it is off the screen or lies still. */
static bool piece_over(uint32_t object) {
    if (!sor1_on_screen(object)) return true;
    if ((int16_t)sor1_r16(object + 0x2Cu) <= 0x80) sor1_w32(object + 0x20u, 0u);
    if ((int16_t)sor1_r16(object + 0x18u) >= 0xA0) {
        sor1_w32(object + 0x18u, 0x00A00000u);
        const int32_t speed = (int32_t)sor1_r32(object + 0x24u);
        if (speed < 0x10000) return true;
        sor1_w32(object + 0x24u, 0u - (uint32_t)(speed >> 1));
    }
    sor1_w32(object + 0x24u, sor1_r32(object + 0x24u) + sor1_r32(object + 0x62u));
    sor1_move(object);
    return false;
}

/* Halve a speed `by` times. */
static void slower(uint32_t speed, uint32_t by) { sor1_w32(speed, (uint32_t)((int32_t)sor1_r32(speed) >> by)); }

static uint16_t way(uint32_t entry) { return sor1_be16(sor1_data(entry, 2u)); }
static uint16_t way_step(uint32_t entry) { return (uint16_t)(int16_t)(int8_t)sor1_data(entry, 1u)[0]; }

/* @routine $00B38A
 * A jump to $0140DC: a shot. Entry +$58 of the table at $0350FC has its speeds, frame and first
 * step; +$59 turns it to the other side. A player's blow sends it back, slowly. */
void sor1_shot(uint32_t object) {
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        const bool other_side = sor1_r8(object + 0x59u) != 0u;
        const uint32_t entry = 0x0350FCu + sor1_r8(object + 0x58u) * 8u;
        sor1_sound_queue(0xB8u);
        sor1_list_join(object);
        sor1_w32(object + 4u, ANIMATIONS);
        sor1_tile_animation(object, 0x225Cu, other_side ? 0x22u : 0x20u);
        flags_on(object, 0x40u);
        const uint32_t speed = (uint32_t)way(entry) << 8;
        const uint16_t step = way_step(entry + 6u);
        sor1_w32(object + 0x1Cu, other_side ? 0u - speed : speed);
        sor1_w32(object + 0x20u, (uint32_t)way(entry + 2u) << 8);
        sor1_w8(object + 0x0Au, (uint8_t)way(entry + 4u));
        sor1_w16(object + 0x14u, (uint16_t)(sor1_r16(object + 0x14u) + way_step(entry + 7u)));
        sor1_w16(object + 0x10u, (uint16_t)(sor1_r16(object + 0x10u) + (other_side ? 0u - step : step)));
        sor1_w16(object + 0x18u, (uint16_t)(sor1_r16(object + 0x18u) - 0x30u));
        set_state(object, 1u);
        return;
    }
    if (state == 2u) {
        if (piece_over(object)) sor1_object_clear(object);
        return;
    }
    if (!sor1_on_screen(object) || (int32_t)sor1_r32(object + 0x14u) > 0x708000) {
        sor1_list_leave(object);
        sor1_object_clear(object);
        return;
    }
    const uint8_t touch = sor1_touch(object);
    if (touch == 3u) {
        sor1_w16(object + 0x7Cu, 0u);
        return;
    }
    if (touch == 1u) {
        sor1_w8(object + 0x34u, 0x14u);
        sor1_w8((0xFF0000u | sor1_r16(object + 0x3Eu)) + 0x7Du, 1u);
    } else if (touch == 2u) {
        sor1_w32(object + 0x1Cu, 0u - sor1_r32(object + 0x1Cu));
        slower(object + 0x1Cu, 3u);
        slower(object + 0x20u, 3u);
        sor1_w32(object + 0x24u, 0xFFFD0000u);
        sor1_w32(object + 0x62u, 0x14000u);
        sor1_w8(object + 0x0Au, 2u);
        set_state(object, 2u);
        sor1_list_leave(object);
    }
    sor1_move(object);
}

/* @routine $00B390
 * A jump to $014266: a piece that goes the way of a shot (+$58, +$59), much slower, in a bow; with +$5A
 * at half the speed and falling slowly. */
void sor1_shot_piece(uint32_t object) {
    if (sor1_r8(object + 0x30u) != 0u) {
        if (piece_over(object)) sor1_object_clear(object);
        return;
    }
    const uint32_t entry = 0x0350FCu + sor1_r8(object + 0x58u) * 8u;
    flags_on(object, 0x44u);
    sor1_w32(object + 4u, ANIMATIONS);
    sor1_tile_animation(object, 0x225Cu, 0x24u);
    const uint32_t speed = (uint32_t)way(entry) << 5;
    sor1_w32(object + 0x1Cu, sor1_r8(object + 0x59u) != 0u ? 0u - speed : speed);
    sor1_w32(object + 0x20u, (uint32_t)way(entry + 2u) << 4);
    set_state(object, 1u);
    if (sor1_r8(object + 0x5Au) == 0u) {
        sor1_w16(object + 0x18u, (uint16_t)(sor1_r16(object + 0x18u) - 0x30u));
        sor1_w32(object + 0x24u, 0xFFFA0000u);
        sor1_w32(object + 0x62u, 0x1C000u);
    } else {
        slower(object + 0x1Cu, 1u);
        slower(object + 0x20u, 1u);
        sor1_w32(object + 0x24u, 0xFFFC0000u);
        sor1_w32(object + 0x62u, 0x2000u);
    }
}

/* Note in +$58 that the one of the two at `link` is beaten (its +$68), and clear it and what is
 * at its +$50. */
static void beaten(uint32_t object, uint32_t link, uint8_t bit) {
    const uint32_t boss = 0xFF0000u | sor1_r16(object + link);
    if (sor1_r8(boss + 0x68u) == 0u) return;
    sor1_w8(object + 0x58u, (uint8_t)(sor1_r8(object + 0x58u) + bit));
    sor1_object_clear(0xFF0000u | sor1_r16(boss + 0x50u));
    sor1_object_clear(boss);
}

/* @routine $00B39C
 * A jump to $014318: watches two bosses of kind $30 (+$50 and +$52) until both are beaten: the
 * stage's clock ($FFFB0C) and $FFFA71 are set then, or, with +$40, it ends in sor1_enemy_off(). The original
 * looks for the second one again and again while the first in the group has its +$41 set, which
 * would not end. */
void sor1_boss_pair(uint32_t object) {
    if (sor1_r8(object + 0x30u) == 0u) {
        uint32_t other;
        flags_on(object, 9u);
        sor1_w8(object + 0x40u, sor1_r8((0xFF0000u | sor1_r16(object + 0x50u)) + 0x40u));
        (void)sor1_object_find(1u, 0x30u, &other);
        sor1_w16(object + 0x52u, (uint16_t)other);
        set_state(object, 1u);
    }
    if (sor1_r8(object + 0x59u) == 3u) {
        sor1_w8(object + 0x59u, 0u);
        sor1_enemies_beat();
    }
    beaten(object, 0x50u, 1u);
    beaten(object, 0x52u, 2u);
    if (sor1_r8(object + 0x58u) != 3u) return;
    if (sor1_r8(object + 0x40u) != 0u) {
        sor1_object_clear(object);
        sor1_enemy_off();
        return;
    }
    sor1_w16(0xFFFB0Cu, 0x40u);
    sor1_w8(0xFFFA71u, 1u);
}
