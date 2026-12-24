/* Batch 46: the boss who may come as a pair (kind $30), each with a second part (+$50). */
#include "sor1_game.h"

enum { ANIMATIONS = 0x034B94, TILE = 0x225C, FALL_TILE = 0x2343, THROW_TILE = 0x23FE };

static void set_sub(uint32_t object, uint8_t sub) { sor1_w8(object + 0x5Bu, sub); }
static void set_state(uint32_t object, uint8_t state) {
    set_sub(object, 0u);
    sor1_w8(object + 0x30u, state);
}
static void flags_on(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) | bits); }
static void flags_off(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) & (uint8_t)~bits); }
static uint32_t part(uint32_t object) { return sor1_r16(object + 0x50u); }
static uint32_t held(uint32_t object) { return sor1_r16(object + 0x5Cu); }
static bool faces_left(uint32_t object) { return (sor1_r8(object + 9u) & 2u) != 0u; }
static void let_go(uint32_t object) { sor1_w8(object + 0x37u, sor1_r8(object + 0x37u) | 2u); }
static void not_freed(uint32_t object) { sor1_w8(object + 0x37u, sor1_r8(object + 0x37u) & 0xFBu); }
static void negate(uint32_t at) { sor1_w32(at, 0u - sor1_r32(at)); }
static void add_to(uint32_t at, uint32_t from) { sor1_w32(at, sor1_r32(at) + sor1_r32(from)); }
static void frame_next(uint32_t object) { sor1_w8(object + 0x0Au, sor1_r8(object + 0x0Au) + 1u); }
static void both_on(uint32_t object) {
    flags_on(object, 4u);
    flags_on(part(object), 4u);
}
static void both_off(uint32_t object) {
    flags_off(object, 4u);
    flags_off(part(object), 4u);
}

/* Count the word at `at` down; true at 0. */
static bool counted(uint32_t at) {
    const uint16_t left = (uint16_t)(sor1_r16(at) - 1u);
    sor1_w16(at, left);
    return left == 0u;
}

/* Take `amount` from the strength; true when none is left. */
static bool weaker(uint32_t object, int16_t amount) {
    const int32_t left = (int16_t)sor1_r16(object + 0x32u) - amount;
    sor1_w16(object + 0x32u, (uint16_t)left);
    return left <= 0;
}

static void thrown(uint32_t object) {
    set_state(object, 6u);
    sor1_thrown_speed(object);
}

/* Shake a pixel (+$5E) from side to side. */
static void shake(uint32_t object) {
    const uint16_t step = sor1_r16(object + 0x5Eu);
    sor1_w16(object + 0x10u, (uint16_t)(sor1_r16(object + 0x10u) + step));
    sor1_w16(object + 0x5Eu, (uint16_t)(0u - step));
}

static void hurt_pose(uint32_t object) {
    sor1_w16(object + 0x54u, 0x0Au);
    sor1_both_animation(object, TILE, 0x22u);
    flags_on(part(object), 1u);
}

/* Choose again after `time` calls (state 2). */
static void choose_after(uint32_t object, uint16_t time) {
    sor1_w16(object + 0x54u, time);
    set_state(object, 2u);
}

/* The object of kind $39, if there is one, notes that this one (bit 0 of +$41) has fallen; else
 * sor1_enemies_beat(). Not for one with bit 0 of +$40. */
static void fallen(uint32_t object) {
    uint32_t pair;
    set_state(object, 0x0Cu);
    if ((sor1_r8(object + 0x40u) & 1u) != 0u) return;
    if (!sor1_object_find(1u, 0x39u, &pair)) {
        sor1_enemies_beat();
        return;
    }
    sor1_w8(pair + 0x59u, sor1_r8(pair + 0x59u) | ((sor1_r8(object + 0x41u) & 1u) != 0u ? 2u : 1u));
}

/* State 0: makes the second part (kind $31), and, for the second of a pair, the object that
 * watches both (kind $39). */
static void starts(uint32_t object) {
    uint32_t made;
    sor1_w8(0xFFFA53u, sor1_r8(0xFFFA53u) & 0xFEu);
    flags_on(object, 8u);
    (void)sor1_enemy_free(&made);
    sor1_w8(made, 0x31u);
    sor1_w16(object + 0x50u, (uint16_t)made);
    sor1_w32(made + 4u, ANIMATIONS);
    flags_on(made, (uint8_t)(0x40u | (sor1_r8(object + 1u) & 0x10u)));
    sor1_find_30(object);
    if (sor1_r8(object + 0x41u) != 0u && (sor1_r8(object + 0x40u) & 1u) == 0u) {
        (void)sor1_enemy_free(&made);
        sor1_w8(made, 0x39u);
        sor1_w16(made + 0x50u, (uint16_t)object);
    }
    sor1_pair_strength(object);
    set_state(object, 1u);
    sor1_w32(object + 4u, ANIMATIONS);
    sor1_aim_word(object);
    sor1_w32(object + 0x1Cu, 0x40000u);
    sor1_both_dash(object);
}

/* State 1: goes to the player's depth. */
static void nears(uint32_t object) {
    uint16_t far_x;
    if (sor1_r8(object + 0x5Bu) == 0u) {
        both_on(object);
        set_sub(object, 1u);
        sor1_both_dash(object);
        sor1_both_look(object);
        return;
    }
    if (sor1_touched(object) != 0u) return;
    sor1_both_toward(object);
    const uint8_t far = sor1_aim_far(object, 0x18u, 0x10u, &far_x);
    if ((far & 1u) != 0u) {
        add_to(object + 0x14u, object + 0x20u);
        if ((far & 2u) != 0u) add_to(object + 0x10u, object + 0x1Cu);
        sor1_other_with(object, 0u);
        return;
    }
    both_off(object);
    sor1_w16(object + 0x54u, 4u);
    sor1_w8(object + 0x30u, 2u);
}

/* State 2: after its time, what comes next by the distance: nearer (1), a charge (7) or back (3). */
static void chooses(uint32_t object) {
    uint16_t far_x;
    if (sor1_touched(object) != 0u) return;
    if (!counted(object + 0x54u)) {
        sor1_both_toward(object);
        return;
    }
    const bool plain = (sor1_r8(object + 0x40u) & 0x0Fu) == 0u;
    uint8_t next = 7u;
    if ((sor1_aim_far(object, 0x18u, plain ? 0x10u : 0x18u, &far_x) & 1u) != 0u) {
        next = 1u;
    } else if (plain && (int16_t)far_x > 0x50 && (int16_t)far_x <= 0x70 && sor1_on_screen(object)) {
        next = 3u;
    }
    set_state(object, next);
}

/* State 3: goes back for 19 calls, or till it is off the screen. */
static void goes_back(uint32_t object) {
    if (sor1_r8(object + 0x5Bu) == 0u) {
        both_on(object);
        sor1_both_dash(object);
        sor1_both_look(object);
        negate(object + 0x1Cu);
        sor1_w32(object + 0x20u, 0u);
        set_sub(object, 1u);
        sor1_w16(object + 0x54u, 0x14u);
        return;
    }
    if (sor1_touched(object) != 0u) return;
    if (sor1_on_screen(object) && !counted(object + 0x54u)) {
        sor1_move(object);
        sor1_other_with(object, 0u);
        return;
    }
    both_off(object);
    sor1_aim_word(object);
    choose_after(object, 4u);
}

/* State 6: thrown (sor1_thrown_speed()), falls, jumps on the floor and lies; with no strength
 * left that is the end (state $C). */
static void falls(uint32_t object) {
    switch (sor1_r8(object + 0x5Bu)) {
    case 0u: {
        const uint32_t other = part(object);
        if ((int16_t)sor1_r16(object + 0x32u) <= 0) sor1_sound_queue(0xDAu);
        flags_off(object, 4u);
        sor1_both_animation(object, FALL_TILE, 0x24u);
        sor1_w32(object + 0x62u, 0x12000u);
        sor1_w32(object + 0x20u, 0u);
        set_sub(object, 1u);
        flags_on(other, 1u);
        flags_off(other, 4u);
        sor1_w8(other + 0x0Au, 0u);
        break;
    }
    case 1u: sor1_rise_step(object); break;
    case 2u: sor1_bounce_step(object); break;
    default:
        sor1_wait_state_a(object);
        if (sor1_r8(object + 0x30u) == 0x0Au && (int16_t)sor1_r16(object + 0x32u) <= 0) fallen(object);
        break;
    }
}

/* State 7: charges; at 16 pixels it strikes, with its second part (+$58, state 2). */
static void charges(uint32_t object) {
    uint16_t far_x;
    const uint32_t other = part(object);
    switch (sor1_r8(object + 0x5Bu)) {
    case 0u:
        flags_on(object, 4u);
        sor1_both_animation(object, TILE, 0x0Au);
        sor1_w32(object + 0x20u, 0u);
        sor1_w32(object + 0x1Cu, 0xFFF40000u);
        sor1_both_toward(object);
        set_sub(object, 1u);
        sor1_w8(object + 0x66u, sor1_on_screen(object) ? 0u : 1u);
        sor1_w8(other + 0x30u, 2u);
        sor1_w8(other + 0x58u, (int16_t)sor1_r16(object + 0x1Cu) < 0 ? 0u : 1u);
        break;
    case 1u: {
        if (sor1_touched(object) != 0u) return;
        if ((sor1_aim_far(object, 0x10u, 0u, &far_x) & 2u) == 0u) {
            flags_off(object, 4u);
            sor1_w16(object + 0x0Au, 1u);
            sor1_w16(object + 0x54u, 2u);
            set_sub(object, 2u);
            sor1_w8(other + 0x58u, 1u);
            return;
        }
        sor1_move(object);
        sor1_other_with(object, 1u);
        const int16_t x = (int16_t)sor1_r16(object + 0x28u);
        if ((int16_t)sor1_r16(object + 0x1Cu) < 0 ? x > 0x80 : x < 0x1C0) return;
        sor1_both_dash(object);
        sor1_both_toward(object);
        choose_after(object, 1u);
        break;
    }
    case 2u:
        if (!counted(object + 0x54u)) return;
        sor1_w16(object + 0x54u, 0x0Fu);
        sor1_both_animation(object, FALL_TILE, 0x14u);
        set_sub(object, 3u);
        flags_on(other, 1u);
        break;
    default:
        if (counted(object + 0x54u)) {
            not_freed(object);
            set_state(object, 3u);
        }
        (void)sor1_touched(object);
        sor1_w8(held(object) + 0x7Cu, 0u);
        break;
    }
}

static void throw_over(uint32_t object) {
    not_freed(object);
    set_state(object, 3u);
}

/* State 8: throws the player (+$5C), in four steps (+$5A, sor1_throw_step()), unless that one gets
 * away. */
static void throws(uint32_t object) {
    const uint32_t player = held(object), other = part(object);
    const uint8_t does = sor1_r8(player + 0x30u);
    if ((int8_t)does > 1 && does != 0x78u && does != 0x79u) {
        if (sor1_r8(player + 0x44u) != 0u || sor1_r8(object + 0x0Au) == 3u) {
            sor1_w8(object + 0x0Au, 3u);
        } else {
            sor1_w8(object + 0x44u, 1u);
        }
        throw_over(object);
        return;
    }
    if (sor1_r8(object + 0x5Bu) == 0u) {
        int16_t depth;
        const uint16_t way = (uint16_t)sor1_aim_way(object, &depth);
        sor1_w16(object + 0x58u, way);
        sor1_both_animation(object, THROW_TILE, 0x18u);
        sor1_both_look(object);
        flags_off(object, 4u);
        sor1_w8(object + 0x5Au, 0u);
        set_sub(object, 1u);
        flags_on(other, 1u);
        flags_off(other, 4u);
        sor1_w8(other + 0x30u, 4u);
        sor1_w16(other + 0x58u, way);
        sor1_w8(player + 0x7Cu, 1u);
        sor1_w8(player + 0x7Du, 2u);
        for (uint32_t at = 0x10u; at <= 0x18u; at += 4u) sor1_w32(player + at, sor1_r32(object + at));
        sor1_w16(player + 0x14u, (uint16_t)(sor1_r16(player + 0x14u) + 1u));
        sor1_throw_step(object);
        sor1_other_with(object, 1u);
        return;
    }
    if (!counted(object + 0x54u)) {
        if (sor1_r8(object + 0x5Au) != 0u) return;
        sor1_w8(player + 0x7Cu, 1u);
        sor1_w8(player + 0x7Du, sor1_r16(object + 0x54u) == 1u ? 0x0Bu : 2u);
        return;
    }
    const uint8_t step = (uint8_t)(sor1_r8(object + 0x5Au) + 1u);
    sor1_w8(object + 0x5Au, step);
    frame_next(object);
    if (step == 2u) {
        sor1_w16(object + 0x0Eu, TILE);
        flags_off(other, 1u);
    } else if (step == 3u) {
        sor1_w16(object + 0x0Eu, THROW_TILE);
        frame_next(other);
        sor1_w8(player + 0x44u, 1u);
        sor1_w8(player + 0x30u, (uint8_t)((does & 0xFEu) | (faces_left(object) ? 1u : 0u)));
    } else if (step == 4u) {
        sor1_w8(object + 0x0Au, 3u);
        throw_over(object);
        return;
    }
    sor1_throw_step(object);
}

/* State 9: thrown backwards by the player: with that one's frames (+$A), down on frame 3, and
 * on in state 6. */
static void is_thrown_back(uint32_t object) {
    const uint8_t frame = sor1_r8(held(object) + 0x0Au), sub = sor1_r8(object + 0x5Bu);
    const int16_t way = (int16_t)sor1_r16(object + 0x58u);
    if (sub == 0u) {
        if (frame == 0u) return;
        sor1_w8(object + 0x5Au, frame);
        sor1_w16(object + 0x0Eu, FALL_TILE);
        frame_next(object);
        set_sub(object, 1u);
        sor1_held_offset(object, 1u, way);
        return;
    }
    if (sub == 1u) {
        if (frame == sor1_r8(object + 0x5Au)) return;
        sor1_w8(object + 0x5Au, frame);
        if (frame == 3u) {
            sor1_shake_start();
            sor1_sound_queue(0xA3u);
            sor1_w16(object + 0x54u, 0x0Au);
            set_sub(object, 2u);
        } else {
            frame_next(object);
            if (sor1_r8(object + 0x0Au) >= 2u) {
                sor1_w8(object + 0x0Au, 2u);
                sor1_w16(object + 0x0Eu, TILE);
            }
        }
        sor1_held_offset(object, 1u, way);
        return;
    }
    if (!counted(object + 0x54u)) return;
    const bool left = !faces_left(object);
    sor1_w8(object + 0x0Au, 3u);
    sor1_w16(object + 0x0Eu, FALL_TILE);
    sor1_w32(object + 0x24u, 0xFFFC0000u);
    sor1_w32(object + 0x62u, 0x8000u);
    sor1_w32(object + 0x1Cu, left ? 0xFFFA0000u : 0x60000u);
    sor1_w32(object + 0x5Eu, left ? 0xFFFFE000u : 0x2000u);
    not_freed(object);
    set_state(object, 6u);
    (void)weaker(object, 5);
}

/* The second part's first frame, on the way the first one looks. */
static void part_rests(uint32_t object) {
    const uint32_t other = part(object);
    flags_off(other, 5u);
    sor1_tile_animation(other, TILE, 2u);
    sor1_both_toward(object);
    sor1_w8(other + 9u, (uint8_t)((sor1_r8(other + 9u) & 0xFDu) | (sor1_r8(object + 9u) & 2u)));
}

/* State $A: gets up. */
static void gets_up(uint32_t object) {
    if (sor1_r8(object + 0x5Bu) != 0u) {
        if (counted(object + 0x54u)) set_state(object, 1u);
        return;
    }
    sor1_both_animation(object, TILE, 0x2Eu);
    sor1_w16(object + 0x54u, 8u);
    set_sub(object, 1u);
    part_rests(object);
    sor1_both_look(object);
    sor1_other_with(object, 2u);
}

/* The object that sor1_touch() leaves in A1 when nothing touches: the last player it looked at. */
static uint32_t last_looked(void) {
    const uint8_t in_game = sor1_r8(0xFFFF18u);
    if ((in_game & 2u) == 0u) return 0xFFB800u;
    const bool ends = (in_game & 1u) != 0u && (sor1_r8(0xFFB859u) & 2u) == 0u && (sor1_r8(0xFFB87Cu) & 1u) != 0u;
    return ends ? 0xFFB800u : 0xFFB880u;
}

/* The time in a player's hold is over while he does step 9 (+$7D): the boss throws one that its
 * blow meets then, or goes back. */
static void hold_over(uint32_t object) {
    const uint8_t touch = sor1_touch(object);
    const uint32_t other = touch != 0u ? sor1_r16(object + 0x3Eu) : last_looked();
    if (sor1_r8(other) == 1u) sor1_w16(object + 0x5Cu, sor1_r16(object + 0x3Eu));
    if (touch == 1u) {
        sor1_w8(other + 0x7Cu, 1u);
        sor1_w8(other + 0x7Du, 2u);
        set_state(object, 8u);
    } else {
        sor1_w8(other + 0x7Cu, 0u);
        set_state(object, 3u);
    }
}

/* What the player who holds it does (that one's +$7D, 0 to $B in the original's table; 12 does
 * nothing here, D-144). */
static void held_step(uint32_t object, uint32_t player) {
    switch (sor1_r8(player + 0x7Du)) {
    case 0u:
        sor1_w8(player + 0x7Cu, 0u);
        set_state(object, 3u);
        break;
    case 3u:
        set_sub(object, 2u);
        sor1_hurt_thrown(object, sor1_r8(player + 0x34u));
        if (sor1_r8(object + 0x30u) == 6u) let_go(object);
        break;
    case 4u:
        sor1_w16(object + 0x54u, 6u);
        set_sub(object, 4u);
        break;
    case 5u:
    case 7u: set_state(object, 0x0Eu); break;
    case 6u: set_state(object, 0x0Du); break;
    case 9u: sor1_w16(object + 0x54u, 0x1Eu); break;
    default: break;
    }
}

/* State $B: a player holds it. */
static void is_held(uint32_t object) {
    const uint32_t player = held(object);
    switch (sor1_r8(object + 0x5Bu)) {
    case 0u: {
        uint16_t height;
        sor1_both_dash(object);
        both_off(object);
        sor1_place_3e(object);
        const bool left = faces_left(sor1_r16(object + 0x3Eu));
        sor1_w8(object + 9u, (uint8_t)((sor1_r8(object + 9u) & 0xFDu) | (left ? 0u : 2u)));
        sor1_w16(object + 0x10u, (uint16_t)(sor1_r16(object + 0x10u) + (left ? 0xFFE8u : 0x18u)));
        (void)sor1_ground_here(object, &height);
        sor1_w16(object + 0x18u, height);
        sor1_w16(object + 0x1Au, 0u);
        sor1_both_look(object);
        sor1_w16(object + 0x54u, 0x28u);
        set_sub(object, 1u);
        sor1_other_with(object, 0u);
        break;
    }
    case 1u: {
        const bool freed = (sor1_r8(object + 0x37u) & 4u) != 0u;
        not_freed(object);
        if (freed) {
            set_state(object, 3u);
        } else if (!counted(object + 0x54u)) {
            held_step(object, player);
        } else if (sor1_r8(player + 0x7Du) == 9u) {
            hold_over(object);
        } else {
            let_go(object);
            set_state(object, 3u);
        }
        break;
    }
    case 2u:
        sor1_sound_queue(0xB2u);
        sor1_w16(object + 0x5Eu, 1u);
        hurt_pose(object);
        set_sub(object, 3u);
        break;
    case 3u:
        if (counted(object + 0x54u)) {
            set_sub(object, 0u);
        } else {
            shake(object);
        }
        break;
    default:
        if (!counted(object + 0x54u)) return;
        (void)weaker(object, sor1_r8(player + 0x34u));
        if (sor1_r8(player + 0x7Cu) == 3u) let_go(object);
        thrown(object);
        break;
    }
}

/* Whether every other one of its kind is beaten too (state $C), or is not there. */
static bool all_beaten(uint32_t object) {
    for (uint32_t other = 0xFFB900u; other < 0xFFC900u; other += 0x80u) {
        if (sor1_r8(other) == 0x30u && (other & 0xFFFFu) != (object & 0xFFFFu) && sor1_r8(other + 0x30u) != 0x0Cu) return false;
    }
    return true;
}

/* @inside $0154B4
 * Entry $A of the scores for a player: player 1 or 2 by bits 0 of +$69 and +$6A, if +$69 has it, else
 * the one at +$5C. */
static void score(uint32_t object) {
    const uint8_t by = sor1_r8(object + 0x69u), second = sor1_r8(object + 0x6Au);
    bool two = held(object) != 0xB800u;
    sor1_w8(object + 0x69u, by & 0xFEu);
    if ((by & 1u) != 0u) {
        sor1_w8(object + 0x6Au, second & 0xFEu);
        two = (second & 1u) != 0u;
    }
    sor1_score_add_entry(two ? 0xFFFF14u : 0xFFFF0Cu, 0x0Au);
}

/* The last step of state $C. One that is watched (kind $39) sets its +$68, but not with 2 in +$49's high
 * digit. Else, with 0 there, the stage ends, and with more only the object. */
static void ends(uint32_t object) {
    uint32_t pair;
    const uint8_t place = sor1_r8(object + 0x49u) >> 4;
    const bool watched = sor1_object_find(1u, 0x39u, &pair);
    if (place != 2u && watched) {
        sor1_w8(object + 0x68u, 1u);
        return;
    }
    if (place == 0u) {
        sor1_w16(0xFFFB0Cu, 0x40u);
        sor1_w8(0xFFFA79u, 1u);
        sor1_w8(0xFFFA71u, 1u);
        /* The original clears the second part with what the search left in D1. */
        for (uint32_t i = 0, at = part(object); i < 4u; i++) at = sor1_fill32(at, 0x0000FFFFu);
        return;
    }
    if (watched) sor1_object_clear(pair);
    sor1_object_clear(part(object));
    sor1_object_clear(object);
    sor1_enemy_off();
}

/* State $C: beaten: gets up, is hurt, falls for good and shakes up and down, gives its score and blinks;
 * with a number in +$40's low digit only the last two. */
static void is_beaten(uint32_t object) {
    switch (sor1_r8(object + 0x5Bu)) {
    case 0u: {
        uint32_t pair;
        if ((sor1_r8(object + 0x40u) & 1u) == 0u && (!sor1_object_find(1u, 0x39u, &pair) || all_beaten(object))) sor1_w8(0xFFFA79u, 1u);
        if ((sor1_r8(object + 0x40u) & 0x0Fu) != 0u) {
            sor1_w16(object + 0x54u, 0x50u);
            set_sub(object, 4u);
            score(object);
            return;
        }
        sor1_both_animation(object, TILE, 0x2Eu);
        sor1_w16(object + 0x54u, 0x14u);
        set_sub(object, 1u);
        part_rests(object);
        sor1_other_with(object, 2u);
        break;
    }
    case 1u:
        if (!counted(object + 0x54u)) return;
        hurt_pose(object);
        set_sub(object, 2u);
        sor1_w16(object + 0x54u, 0x14u);
        break;
    case 2u: {
        const uint32_t other = part(object);
        if (!counted(object + 0x54u)) return;
        sor1_w16(object + 0x54u, 0x0Au);
        sor1_w16(object + 0x58u, 0xFFFEu);
        negate(object + 0x1Cu);
        flags_off(object, 4u);
        sor1_both_animation(object, FALL_TILE, 0x24u);
        frame_next(object);
        sor1_w32(object + 0x20u, 0u);
        set_sub(object, 3u);
        sor1_w32(object + 0x18u, 0xA00000u);
        sor1_sound_queue(0xA3u);
        flags_on(other, 1u);
        flags_off(other, 4u);
        sor1_w8(other + 0x0Au, 0u);
        break;
    }
    case 3u:
        if (!counted(object + 0x54u)) {
            const uint16_t step = sor1_r16(object + 0x58u);
            sor1_w16(object + 0x18u, (uint16_t)(sor1_r16(object + 0x18u) + step));
            sor1_w16(object + 0x58u, (uint16_t)(0u - step));
            return;
        }
        sor1_w32(object + 0x18u, 0xA00000u);
        sor1_w16(object + 0x54u, 0x50u);
        set_sub(object, 4u);
        score(object);
        break;
    case 4u: {
        if (counted(object + 0x54u)) {
            set_sub(object, 5u);
            return;
        }
        const int16_t left = (int16_t)sor1_r16(object + 0x54u);
        if (left > 0x3C) return;
        const uint8_t flags = (uint8_t)((sor1_r8(object + 1u) | 0x40u) & 0xDFu);
        sor1_w8(object + 1u, left < 0x28 ? flags | 1u : flags ^ (uint8_t)(left & 1));
        break;
    }
    default: ends(object); break;
    }
}

/* State $E: thrown over the shoulder, and down on its back. */
static void is_thrown(uint32_t object) {
    switch (sor1_r8(object + 0x5Bu)) {
    case 0u:
        flags_on(part(object), 1u);
        sor1_thrown_over(object, FALL_TILE, 0x30u);
        break;
    case 1u: sor1_thrown_over(object, FALL_TILE, 0x30u); break;
    case 2u:
        if ((int16_t)sor1_r16(object + 0x18u) < 0xA0) {
            add_to(object + 0x24u, object + 0x62u);
        } else {
            sor1_shake_start();
            sor1_sound_queue(0xA3u);
            sor1_w32(object + 0x18u, 0xA00000u);
            sor1_w32(object + 0x24u, 0xFFFD0000u);
            sor1_w16(object + 0x54u, 0u);
            set_sub(object, 3u);
        }
        sor1_move(object);
        break;
    case 3u:
        sor1_bounce(object);
        if (sor1_r16(object + 0x54u) != 0x1Eu) return;
        sor1_list_leave(object);
        if (weaker(object, 4)) {
            sor1_sound_queue(0xDAu);
            fallen(object);
            return;
        }
        sor1_w32(object + 0x1Cu, (uint32_t)((int32_t)sor1_r32(object + 0x1Cu) >> 1));
        sor1_w32(object + 0x24u, 0u);
        sor1_w16(object + 0x54u, 5u);
        set_sub(object, 4u);
        break;
    default:
        if (!counted(object + 0x54u)) {
            sor1_move(object);
            return;
        }
        not_freed(object);
        set_state(object, 0x0Au);
        break;
    }
}

/* State $F: hit by a thing of kind $C: its hurt pose three times (+$58): 10 calls
 * with it, then 11 without, 10 after the last. */
static void is_stunned(uint32_t object) {
    const uint8_t sub = sor1_r8(object + 0x5Bu);
    if (sub <= 1u) {
        if (sub == 0u) sor1_w8(object + 0x58u, 3u);
        hurt_pose(object);
        sor1_both_look(object);
        set_sub(object, 2u);
        return;
    }
    const bool over = counted(object + 0x54u);
    if (sub == 2u) {
        if (over) {
            sor1_w16(object + 0x54u, 0x0Au);
            set_sub(object, 3u);
            sor1_both_dash(object);
            both_off(object);
        }
    } else if (over) {
        const uint8_t left = (uint8_t)(sor1_r8(object + 0x58u) - 1u);
        sor1_w8(object + 0x58u, left);
        if ((int8_t)left <= 0) {
            sor1_aim_word(object);
            sor1_both_dash(object);
            sor1_both_toward(object);
            choose_after(object, 1u);
            return;
        }
        set_sub(object, 1u);
    }
    (void)sor1_touched(object);
}

/* $FFFA53, with strength left, throws down one that does not fall and is not held, and is set again while
 * another one of its kind does not fall yet. $FFFA1A, once it is over (+$67), takes 10 of the strength,
 * notes for whom (+$69, +$6A) if none is left, and throws it down. False: nothing more this call. */
static bool all_thrown(uint32_t object) {
    const uint8_t down = sor1_r8(0xFFFA53u), state = sor1_r8(object + 0x30u);
    sor1_w8(0xFFFA53u, down & 0xFEu);
    if ((down & 1u) != 0u) {
        if ((int16_t)sor1_r16(object + 0x32u) <= 0 || state == 6u || state == 0x0Bu) return true;
        for (uint32_t other = 0xFFB900u; other < 0xFFC900u; other += 0x80u) {
            if (sor1_r8(other) != 0x30u || (other & 0xFFFFu) == (object & 0xFFFFu)) continue;
            if (sor1_r8(other + 0x30u) == 6u) break;
            sor1_w8(0xFFFA53u, sor1_r8(0xFFFA53u) | 1u);
        }
        thrown(object);
        return true;
    }
    if (sor1_r8(0xFFFA1Au) != 0u) {
        sor1_w8(object + 0x67u, 1u);
        return false;
    }
    if (sor1_r8(object + 0x67u) == 0u) return true;
    sor1_w8(object + 0x67u, 0u);
    if (weaker(object, 0x0A)) {
        sor1_w8(object + 0x69u, 1u);
        if (sor1_r8(0xFFFA1Cu) != 0u) sor1_w8(object + 0x6Au, 1u);
    }
    if (state == 8u) sor1_w8(held(object) + 0x44u, 1u);
    if (state != 0u) thrown(object);
    return true;
}

/* @routine $00B36C
 * A jump to $0143D0: a boss that may come as a pair (states 0 to $F, their steps in +$5B). It
 * stops while no player is in the game. */
void sor1_boss_pair_one(uint32_t object) {
    if (sor1_r8(0xFFB800u) != 1u && sor1_r8(0xFFB880u) != 1u) {
        both_off(object);
        return;
    }
    if (!all_thrown(object)) return;
    switch (sor1_r8(object + 0x30u)) {
    case 0x0u: starts(object); break;
    case 0x1u: nears(object); break;
    case 0x2u: chooses(object); break;
    case 0x3u: goes_back(object); break;
    case 0x4u:
        sor1_w16(object + 0x5Eu, 1u);
        hurt_pose(object);
        sor1_both_look(object);
        sor1_w8(object + 0x30u, 5u);
        break;
    case 0x5u:
        if (counted(object + 0x54u)) {
            set_state(object, 3u);
        } else {
            shake(object);
        }
        break;
    case 0x6u: falls(object); break;
    case 0x7u: charges(object); break;
    case 0x8u: throws(object); break;
    case 0x9u: is_thrown_back(object); break;
    case 0xAu: gets_up(object); break;
    case 0xBu: is_held(object); break;
    case 0xCu: is_beaten(object); break;
    case 0xDu:
        if (sor1_r8(object + 0x5Bu) == 0u) flags_on(part(object), 1u);
        sor1_held_behind(object, TILE, 0x28u, 9u, 3u);
        break;
    case 0xEu: is_thrown(object); break;
    case 0xFu: is_stunned(object); break;
    default: break;
    }
}
