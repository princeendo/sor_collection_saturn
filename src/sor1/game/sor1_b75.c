/* Batch 75: the enemies of types $27 and $2A, and the thing of type $28 that $27 throws. */
#include "sor1_enemy.h"

static uint32_t new_thing(uint32_t enemy) {
    uint32_t thing;
    (void)sor1_enemy_free(&thing);
    sor1_w8(thing, 0x28u);
    sor1_w16(thing + 0x42u, (uint16_t)enemy);
    return thing;
}

/* Bit 0 of +$52: the things of an enemy of type $27 are there. */
static void has_things(uint32_t enemy) {
    uint32_t thing;
    const uint8_t marks = sor1_r8(enemy + 0x52u);
    sor1_w8(enemy + 0x52u, marks | 1u);
    if ((marks & 1u) != 0u || !sor1_enemy_free(&thing)) return;
    sor1_w8(thing, 0x28u);
    sor1_w16(thing + 0x42u, (uint16_t)enemy);
    sor1_w16(thing + 0x30u, 0x0500u);
}

static void lost_things(uint32_t enemy) {
    if (sor1_r8(enemy + 0x30u) == 2u) sor1_w8(enemy + 0x52u, 0u);
}

/* @routine $00F7C0
 * Whether an enemy of type $27 is hit (sor1_enemy_hit() < 0): it loses its things (+$52). */
bool sor1_enemy_hit_things(uint32_t enemy) {
    if (hit_by(enemy) >= 0) return false;
    sor1_w8(enemy + 0x52u, 0u);
    return true;
}

/* State 7, with the target less than $40 pixels away: true. */
static bool too_near(uint32_t enemy) {
    if (between(target_of(enemy), enemy, 0x10u) >= 0x40u) return false;
    state(enemy, 0x0700u);
    return true;
}

/* `by`, or as far to the left, on the side of the target that the enemy is on. */
static uint16_t to_own_side(uint32_t enemy, uint16_t by) {
    return (int16_t)sor1_r16(enemy + 0x10u) > (int16_t)sor1_r16(target_of(enemy) + 0x10u) ? by : negated(by);
}

/* State 15: it leaps to a place by the target, moved at random, and stands there for 4 frames. */
static void leaps(uint32_t enemy) {
    if (once(enemy, 1u)) {
        (void)sor1_animation_face(enemy, 0x20u);
        frames_go(enemy, false);
        const uint8_t *off = sor1_data(0x01031Au + (sor1_random() & 0x0Fu) * 2u, 2u);
        place(enemy);
        sor1_w16(enemy + 0x60u, (uint16_t)(sor1_r16(enemy + 0x60u) + (uint32_t)(int32_t)(int8_t)off[0]));
        sor1_w16(enemy + 0x62u, (uint16_t)(sor1_r16(enemy + 0x62u) + (uint32_t)(int32_t)(int8_t)off[1]));
        sor1_w16(enemy + 0x64u, sor1_be16(sor1_data(0x00F3AAu + (sor1_r8(enemy + 0x15u) & 3u) * 2u, 2u)));
        const uint16_t up = (uint16_t)(int16_t)(int8_t)sor1_data(0x00F3B2u + (sor1_r8(0xFFFB09u) & 3u), 1u)[0];
        sor1_w16(enemy + 0x24u, up);
        sor1_w16(enemy + 0x18u, (uint16_t)(sor1_r16(enemy + 0x18u) + up));
        (void)sor1_go_to_place(enemy);
    }
    if (hit_by(enemy) < 0) {
        if (sor1_r8(enemy + 0x30u) != 2u) return;
        (void)weakened(enemy, other_of(enemy));
        state(enemy, 0x0300u);
        return;
    }
    if (!flag(enemy, 4u)) {
        if (!sor1_enemy_walk(enemy)) return;
        (void)once(enemy, 4u);
        sor1_w8(enemy + 0x50u, 4u);
        frame(enemy, 1u);
    }
    if (counted(enemy + 0x50u)) state(enemy, sor1_be16(sor1_data(0x00F3A2u + (sor1_r8(enemy + 0x11u) & 3u) * 2u, 2u)));
}

/* State 16: it stands for 10 to 17 frames, and when that is odd turns every third. */
static void stands_about(uint32_t enemy) {
    if (once(enemy, 1u)) {
        const uint8_t frames = (uint8_t)((sor1_random() & 7u) + 0x0Au);
        sor1_w8(enemy + 0x50u, frames);
        if ((frames & 1u) != 0u) {
            (void)once(enemy, 2u);
            sor1_w8(enemy + 0x51u, 3u);
        }
    }
    if (!sor1_enemy_rest(enemy)) return;
    if (flag(enemy, 2u) && counted(enemy + 0x51u)) {
        sor1_w8(enemy + 0x51u, 3u);
        turn(enemy);
    }
    if (counted(enemy + 0x50u)) state(enemy, 0x0F00u);
}

/* State 14: it throws three things, each at the start of the animation. */
static void throws_three(uint32_t enemy) {
    if (once(enemy, 1u)) {
        (void)sor1_animation_face(enemy, 0x14u);
        sor1_w16(enemy + 0x0Cu, 0x0303u);
        frames_go(enemy, true);
        sor1_w8(enemy + 0x50u, 4u);
        sor1_w8(enemy + 0x52u, 0u);
    }
    if (hit_by(enemy) < 0 || too_near(enemy)) return;
    const uint8_t now = sor1_r8(enemy + 0x0Au);
    if (now == 2u) flag_clear(enemy, 2u);
    if (now != 0u || !once(enemy, 2u)) return;
    if (counted(enemy + 0x50u)) state(enemy, 0x0100u);
    else sor1_w8(new_thing(enemy) + 0x40u, 1u);
}

/* State 13: it goes to places at random at its side of the screen, eight of them. */
static void keeps_to_side(uint32_t enemy) {
    if (once(enemy, 1u)) {
        (void)sor1_animation_face(enemy, 0u);
        frames_go(enemy, true);
        sor1_w8(enemy + 0x50u, 8u);
    }
    if (hit_by(enemy) < 0 || too_near(enemy)) return;
    if (once(enemy, 8u)) {
        sor1_w16(enemy + 0x60u, (uint16_t)(sor1_r16(0xFFE002u) + (faces_left(enemy) ? 0x0120u : 0x20u)));
        sor1_w16(enemy + 0x62u, sor1_data(0x00F53Cu + (sor1_random() & 7u), 1u)[0]);
        const uint8_t *pace = sor1_data(0x00DD68u + (sor1_random() & 3u) * 4u, 4u);
        sor1_w16(enemy + 0x64u, sor1_be16(pace));
        sor1_w16(enemy + 0x0Cu, sor1_be16(pace + 2));
    }
    if (sor1_go_to_place(enemy)) {
        if (counted(enemy + 0x50u)) {
            state(enemy, 0x0E00u);
            return;
        }
        flag_clear(enemy, 8u);
    }
    (void)sor1_enemy_walk(enemy);
}

/* State 12: with its things it goes to $6C pixels from the target, for $A0 frames at the most. */
static void comes_with_things(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (!sor1_aim(enemy)) return;
        has_things(enemy);
        if (!sor1_on_screen(enemy)) {
            state(enemy, 0x0700u);
            return;
        }
        (void)sor1_animation_face(enemy, 0u);
        frames_go(enemy, true);
        sor1_w8(enemy + 0x0Du, 1u);
        const uint32_t target = target_of(enemy);
        sor1_w16(enemy + 0x60u, (uint16_t)(sor1_r16(target + 0x10u) + to_own_side(enemy, 0x6Cu)));
        sor1_w16(enemy + 0x62u, sor1_r16(target + 0x14u));
        sor1_w16(enemy + 0x64u, 0x0200u);
        sor1_w8(enemy + 0x50u, 0xA0u);
    }
    if (counted(enemy + 0x50u)) {
        state(enemy, 0x0100u);
        return;
    }
    if (!sor1_enemy_hit_things(enemy)) go_or(enemy, 0x0800u);
}

/* State 8: it goes to the other half of the street in depth, then $28 pixels nearer to
 * the target. */
static void goes_aside(uint32_t enemy) {
    if (once(enemy, 1u)) sor1_w16(enemy + 0x62u, (int16_t)sor1_r16(target_of(enemy) + 0x14u) > 0x20 ? 8u : 0x38u);
    if (sor1_enemy_hit_things(enemy)) return;
    if (!sor1_go_to_place(enemy)) {
        (void)sor1_enemy_walk(enemy);
        return;
    }
    const uint8_t marks = sor1_r8(enemy + 0x54u);
    if ((marks & 1u) == 0u) {
        const bool left_of = (int16_t)sor1_r16(target_of(enemy) + 0x10u) > (int16_t)sor1_r16(enemy + 0x10u);
        sor1_w8(enemy + 0x54u, marks | 1u);
        sor1_w16(enemy + 0x60u, (uint16_t)(sor1_r16(enemy + 0x60u) + (left_of ? 0x28u : 0xFFD8u)));
        return;
    }
    sor1_w8(enemy + 0x54u, 0u);
    state(enemy, 0x0900u);
}

/* State 9: from $28 pixels or less it goes away from the target; from more to state 1, from more
 * than $40 to state 10. */
static void backs_off(uint32_t enemy) {
    if (once(enemy, 1u)) {
        const int16_t apart = (int16_t)between(enemy, target_of(enemy), 0x10u);
        if (!sor1_on_screen(enemy)) {
            state(enemy, 0x0700u);
            return;
        }
        if (apart > 0x28) {
            state(enemy, apart > 0x40 ? 0x0A00u : 0x0100u);
            return;
        }
        sor1_w16(enemy + 0x64u, 0x0380u);
        sor1_w16(enemy + 0x60u, (uint16_t)(sor1_r16(enemy + 0x60u) + to_own_side(enemy, 0x28u)));
    }
    if (!sor1_enemy_hit_things(enemy)) go_or(enemy, 0x0900u);
}

/* State 10: it goes away in X, and in depth to the target's. */
static void lines_up(uint32_t enemy) {
    const uint32_t target = target_of(enemy);
    if (once(enemy, 1u)) {
        const bool right_of = (int16_t)sor1_r16(target + 0x10u) < (int16_t)sor1_r16(enemy + 0x10u);
        const bool above = (int16_t)sor1_r16(target + 0x14u) > (int16_t)sor1_r16(enemy + 0x14u);
        sor1_w32(enemy + 0x1Cu, right_of ? 0x0002C000u : 0xFFFD4000u);
        sor1_w32(enemy + 0x20u, above ? 0x00022000u : 0xFFFDE000u);
    }
    if (sor1_enemy_hit_things(enemy)) return;
    if ((int16_t)between(target, enemy, 0x14u) > 8) (void)sor1_enemy_walk(enemy);
    else state(enemy, sor1_on_screen(enemy) ? 0x0B00u : 0x0700u);
}

/* Whether the throw of an enemy's own two things is over. They set flags 8 and $10 of its +$31. */
static bool throws_own(uint32_t enemy) {
    if (!flag(enemy, 2u)) {
        if (counted(enemy + 0x54u)) return true;
        if (!flag(enemy, 8u)) return false;
        (void)once(enemy, 2u);
        (void)sor1_animation_face(enemy, 0x14u);
        frames_go(enemy, false);
    }
    if (!flag(enemy, 0x10u)) return counted(enemy + 0x50u);
    frames_go(enemy, true);
    if (sor1_r8(enemy + 0x0Au) != 3u) return false;
    if (counted(enemy + 0x51u)) return true;
    flag_clear(enemy, 0x10u);
    frame(enemy, 0u);
    frames_go(enemy, false);
    return false;
}

/* State 11. */
static void throws_things(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, true);
        sor1_w16(enemy + 0x0Cu, 0x0202u);
        sor1_w8(enemy + 0x51u, 2u);
        sor1_w8(enemy + 0x50u, 0x30u);
        sor1_w8(enemy + 0x54u, 0x50u);
    }
    if (sor1_enemy_hit_things(enemy) || !throws_own(enemy)) return;
    state(enemy, 0x0100u);
    sor1_w8(enemy + 0x52u, 0u);
}

/* @routine $00F27E
 * An enemy of type $27, by its state (+$30): it throws things. */
void sor1_enemy_type_27(uint32_t enemy) {
    switch (sor1_r8(enemy + 0x30u)) {
    case 0: (void)sor1_enemy_start(enemy); return;
    case 1: chooses(enemy, 0x00F2DEu); return;
    case 2: sor1_enemy_struck(enemy); return;
    case 3:
        sor1_w8(enemy + 0x52u, 0u);
        sor1_w8(enemy + 0x30u, 0x11u);
        sor1_enemy_down(enemy);
        return;
    case 4: sor1_enemy_waits(enemy); return;
    case 5: sor1_enemy_held(enemy); return;
    case 6: sor1_enemy_out(enemy); return;
    case 7:
        sor1_enemy_around(enemy);
        lost_things(enemy);
        return;
    case 8: goes_aside(enemy); return;
    case 9: backs_off(enemy); return;
    case 10: lines_up(enemy); return;
    case 11: throws_things(enemy); return;
    case 12: comes_with_things(enemy); return;
    case 13: keeps_to_side(enemy); return;
    case 14: throws_three(enemy); return;
    case 15: leaps(enemy); return;
    case 16: stands_about(enemy); return;
    case 17: sor1_enemy_down(enemy); return;
    case 18:
        if (!flag(enemy, 1u)) has_things(enemy);
        sor1_enemy_go(enemy);
        lost_things(enemy);
        return;
    default: sor1_outside_slice(0x01037Cu); return;
    }
}

/* State 0: the first of three of type $2A. It is number 2 (+$40) and makes 1 and 0 beside it; all have it at
 * +$70, and it has them at +$72 and +$74. */
static void three_start(uint32_t enemy) {
    if (!sor1_enemy_start(enemy)) return;
    sor1_w16(enemy + 0x70u, (uint16_t)enemy);
    sor1_w8(enemy + 0x40u, 2u);
    state(enemy, 0x0800u);
    for (uint32_t number = 2u; number-- != 0u;) {
        uint32_t made;
        (void)sor1_enemy_free(&made);
        sor1_w8(made, 0x2Au);
        sor1_w8(made + 1u, (uint8_t)(sor1_r8(made + 1u) | (sor1_r16(0xFFFF02u) == 4u ? 0x18u : 8u)));
        sor1_place_copy(enemy, made);
        sor1_w16(made + 0x10u, (uint16_t)(sor1_r16(made + 0x10u) + (number != 0u ? 0x20u : 0x40u)));
        sor1_w32(made + 4u, sor1_r32(enemy + 4u));
        sor1_w16(made + 0x0Eu, sor1_r16(enemy + 0x0Eu));
        sor1_w16(made + 0x42u, sor1_r16(enemy + 0x42u));
        sor1_w16(made + 0x32u, sor1_r16(enemy + 0x32u));
        sor1_w16(made + 0x70u, sor1_r16(enemy + 0x70u));
        sor1_w8(made + 0x41u, (uint8_t)(sor1_r8(enemy + 0x41u) + number));
        sor1_w8(made + 0x49u, sor1_r8(enemy + 0x49u));
        sor1_w8(made + 0x39u, sor1_r8(enemy + 0x39u));
        sor1_w32(made + 0x66u, sor1_r32(enemy + 0x66u));
        sor1_w8(made + 0x40u, (uint8_t)number);
        state(made, 0x0800u);
        sor1_w16(0xFFFB1Eu, (uint16_t)(sor1_r16(0xFFFB1Eu) + 1u));
        sor1_w16(enemy + (number != 0u ? 0x72u : 0x74u), (uint16_t)made);
    }
}

static uint32_t leader_of(uint32_t enemy) { return object_at(enemy + 0x70u); }
static uint16_t middle_x(void) { return (uint16_t)(sor1_r16(0xFFE002u) + 0xA0u); }

/* State 16 when an enemy is not on the side of the screen that its +$77 says: true. */
static bool wrong_side(uint32_t enemy) {
    const uint8_t left = (int16_t)middle_x() < (int16_t)sor1_r16(enemy + 0x10u) ? 0u : 1u;
    if (left == sor1_r8(enemy + 0x77u)) return false;
    state(enemy, 0x1000u);
    return true;
}

/* The place of one of the three: at the target's depth, the first on its own side of the
 * screen (+$77), the others $80 and $A0 pixels from the middle on that side. */
static void place_in_row(uint32_t enemy) {
    const uint8_t number = sor1_r8(enemy + 0x40u);
    uint16_t by = 0x60u;
    bool left;
    sor1_w16(enemy + 0x62u, sor1_r16(target_of(enemy) + 0x14u));
    if (number == 2u) {
        left = (int16_t)middle_x() >= (int16_t)sor1_r16(enemy + 0x10u);
        sor1_w8(enemy + 0x77u, left ? 1u : 0u);
    } else {
        by = number == 0u ? 0xA0u : 0x80u;
        left = sor1_r8(leader_of(enemy) + 0x77u) != 0u;
    }
    sor1_w16(enemy + 0x60u, (uint16_t)(middle_x() + (left ? negated(by) : by)));
}

/* Whether all three are at their places (+$76 of the first, a bit for each): state 8. */
static bool all_in_row(uint32_t enemy) {
    if (sor1_r8(leader_of(enemy) + 0x76u) != 7u) return false;
    state(enemy, 0x0808u);
    return true;
}

/* State 1: it runs to its place and waits there (15). At the start the original has code for
 * animation frame 2 as well, but the frame has just been set to 1. */
static void three_come(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (!sor1_aim(enemy)) return;
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0u);
        frame(enemy, 1u);
        sor1_w16(enemy + 0x0Cu, 0x0301u);
        sor1_w16(enemy + 0x64u, 0x0400u);
        if (wrong_side(enemy)) return;
    }
    if (hit_by(enemy) < 0 || all_in_row(enemy)) return;
    place_in_row(enemy);
    sor1_face_target(enemy);
    const bool there = sor1_go_to_place(enemy);
    const uint32_t ready = leader_of(enemy) + 0x76u;
    const uint8_t bit = (uint8_t)(1u << (sor1_r8(enemy + 0x40u) & 7u));
    frames_go(enemy, !there);
    if (!there) {
        sor1_w8(ready, sor1_r8(ready) & (uint8_t)~bit);
        (void)sor1_enemy_walk(enemy);
        return;
    }
    sor1_w16(enemy + 0x10u, sor1_r16(enemy + 0x60u));
    sor1_w8(enemy + 0x0Du, 1u);
    sor1_w8(ready, sor1_r8(ready) | bit);
    state(enemy, 0x0F00u);
}

/* State 9: it stands for $10 frames, then runs (14). */
static void three_stand(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, false);
        (void)sor1_animation_face(enemy, 0u);
        frame(enemy, 1u);
        sor1_w8(enemy + 0x50u, 0x10u);
    }
    if (hit_by(enemy) >= 0 && sor1_enemy_rest(enemy) && counted(enemy + 0x50u)) state(enemy, 0x0E00u);
}

/* State 16: a jump over the middle of the screen, or, with flag $40 of +$31, the way it faces. */
static void jumps_over(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0x1Cu);
        sor1_w32(enemy + 0x24u, 0xFFF00000u);
        uint16_t apart = (uint16_t)(middle_x() - sor1_r16(enemy + 0x10u));
        if ((apart & 0x8000u) != 0u) apart = negated(apart);
        const uint16_t speed = sor1_data(0x00FA8Eu + ((apart & 0xFFu) >> 6), 1u)[0];
        const bool left = flag(enemy, 0x40u) ? faces_left(enemy) : sor1_r8(leader_of(enemy) + 0x77u) != 0u;
        flag_clear(enemy, 0x40u);
        sor1_w16(enemy + 0x1Cu, left ? negated(speed) : speed);
    }
    if (sor1_r8(enemy + 0x0Au) == 5u) frames_go(enemy, false);
    uint8_t kind;
    sor1_step_x_ground(enemy);
    if (!sor1_fall(enemy, &kind)) return;
    state(enemy, between(enemy, target_of(enemy), 0x10u) < 0x30u ? 0x0E00u : 0x0100u);
}

/* State 15: it waits at its place for the others. It is of type $25 from then on when the first
 * is gone, or, for the first, one of the others. */
static void waits_in_row(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, false);
        frame(enemy, 1u);
    }
    if (all_in_row(enemy) || hit_by(enemy) < 0) return;
    const bool first = sor1_r8(enemy + 0x40u) == 2u;
    if ((first && sor1_r8(object_at(enemy + 0x72u)) != 0x2Au) ||
        sor1_r8(object_at(enemy + (first ? 0x74u : 0x70u))) != 0x2Au) {
        uint16_t tile;
        (void)sor1_enemy_make(enemy, &tile);
        sor1_w8(enemy, 0x25u);
        state(enemy, 0x0100u);
        sor1_w8(enemy + 0x40u, 0u);
        return;
    }
    place_in_row(enemy);
    if (!sor1_go_to_place(enemy)) state(enemy, 0x0100u);
    else if (!wrong_side(enemy) && between(enemy, target_of(enemy), 0x10u) < 0x30u) state(enemy, 0x1040u);
}

/* State 8: it runs at the target; when that is near, number 0 stands (9), 1 jumps at it (11) and 2 over it
 * (12). With flag 8 of +$31 it is down for 10 frames first. */
static void three_run(uint32_t enemy) {
    const bool down = flag(enemy, 8u);
    if (once(enemy, 1u)) {
        frames_go(enemy, !down);
        (void)sor1_animation_face(enemy, down ? 4u : 0u);
        if (down) {
            frame(enemy, 3u);
            sor1_w8(enemy + 0x50u, 0x0Au);
        } else {
            sor1_w8(leader_of(enemy) + 0x76u, 0u);
            dash(enemy, 0x00040000u);
            sor1_w16(enemy + 0x0Cu, 0x0301u);
        }
    }
    if (down) {
        if (counted(enemy + 0x50u)) state(enemy, 0x0800u);
        return;
    }
    if (hit_by(enemy) < 0) return;
    (void)sor1_enemy_walk(enemy);
    const uint32_t target = target_of(enemy);
    sor1_w16(enemy + 0x14u, sor1_r16(target + 0x14u));
    const uint16_t apart = between(enemy, target, 0x10u);
    switch (sor1_r8(enemy + 0x40u)) {
    case 0: if (apart < 0x50u) state(enemy, 0x0900u); return;
    case 1: if (apart < 0x54u) state(enemy, 0x0B80u); return;
    case 2: if (apart < 0x50u) state(enemy, 0x0C00u); return;
    default: sor1_outside_slice(0x00FBDEu); return;
    }
}

/* @routine $00F7D0
 * An enemy of type $2A, one of three that come together, by its state (+$30). */
void sor1_enemy_type_2a(uint32_t enemy) {
    switch (sor1_r8(enemy + 0x30u)) {
    case 0: three_start(enemy); return;
    case 1: three_come(enemy); return;
    case 2: sor1_enemy_struck(enemy); return;
    case 3: sor1_enemy_down(enemy); return;
    case 4: sor1_enemy_waits(enemy); return;
    case 5: sor1_enemy_held(enemy); return;
    case 6: sor1_enemy_out(enemy); return;
    case 7: sor1_enemy_around(enemy); return;
    case 8: three_run(enemy); return;
    case 9: three_stand(enemy); return;
    case 10: sor1_enemy_strikes_once(enemy); return;
    case 11: sor1_enemy_jumps(enemy); return;
    case 12: sor1_enemy_jumps_high(enemy); return;
    case 13: sor1_enemy_jumps_low(enemy); return;
    case 14: sor1_enemy_runs_in(enemy); return;
    case 15: waits_in_row(enemy); return;
    case 16: jumps_over(enemy); return;
    default: sor1_outside_slice(0x0103AEu); return;
    }
}

/* State 5 of a thing: out of sight, it makes the two of its enemy, 8 frames apart, and goes. */
static void makes_two(uint32_t thing) {
    if (once(thing, 1u)) {
        sor1_w8(thing + 1u, sor1_r8(thing + 1u) | 9u);
        sor1_w8(thing + 0x50u, 2u);
        sor1_w8(thing + 0x51u, 1u);
    }
    uint32_t made;
    if (!counted(thing + 0x51u) || !sor1_enemy_free(&made)) return;
    sor1_w8(made, 0x28u);
    sor1_w16(made + 0x42u, sor1_r16(thing + 0x42u));
    sor1_w8(made + 0x34u, sor1_r8(thing + 0x34u));
    if (counted(thing + 0x50u)) sor1_object_clear(thing);
    else sor1_w8(thing + 0x51u, 8u);
}

/* Another thing that falls from where this one is. */
static void drops_another(uint32_t thing) {
    const uint32_t made = new_thing(target_of(thing));
    if (sor1_r16(0xFFFF02u) == 4u) sor1_w8(made + 1u, sor1_r8(made + 1u) | 0x10u);
    sor1_place_copy(thing, made);
    sor1_w32(made + 4u, sor1_r32(thing + 4u));
    sor1_w16(made + 0x0Eu, sor1_r16(thing + 0x0Eu));
    sor1_w16(made + 8u, sor1_r16(thing + 8u));
    state(made, 0x0300u);
    sor1_w32(made + 0x24u, 0xFFFA0000u);
    sor1_w16(made + 0x1Cu, faces_left(target_of(thing)) ? 4u : 0xFFFCu);
}

/* State 1: it goes up and down between the hands of its enemy (+$42), until that one throws (its
 * state 11): the first goes up (2), the second to the throw (4). */
static void juggled(uint32_t thing) {
    const uint32_t enemy = target_of(thing);
    if (once(thing, 1u)) {
        frames_go(thing, true);
        sor1_w16(thing + 0x18u, 0x80u);
        sor1_w32(thing + 0x24u, 0xFFF70000u);
        sor1_w32(thing + 0x1Cu, 0xFFFF0000u);
        sor1_w16(thing + 0x54u, faces_left(enemy) ? 0xFFF8u : 0x18u);
    }
    const uint8_t touch = sor1_touch(thing);
    if (touch == 2u) {
        if (once(thing, 4u)) {
            drops_another(thing);
            return;
        }
    } else {
        if (touch != 0u) {
            sor1_w8(other_of(thing) + 0x7Cu, 1u);
            sor1_w8(other_of(thing) + 0x7Du, 1u);
        }
        if (sor1_r8(0xFFFF18u) == 0u) {
            state(thing, 0x0300u);
            return;
        }
        flag_clear(thing, 4u);
    }
    if (sor1_r8(enemy) != 0x27u) {
        sor1_object_clear(thing);
        return;
    }
    const uint16_t x = sor1_r16(enemy + 0x10u);
    const uint32_t off = sor1_r32(thing + 0x54u);
    sor1_w16(thing + 0x14u, (uint16_t)(sor1_r16(enemy + 0x14u) + 8u));
    sor1_w16(thing + 0x10u, x);
    sor1_w32(thing + 0x10u, sor1_r32(thing + 0x10u) + off);
    sor1_w32(thing + 0x54u, off + sor1_r32(thing + 0x1Cu));
    if (!flag(thing, 2u)) {
        uint8_t kind;
        (void)sor1_fall(thing, &kind);
        if (sor1_r16(thing + 0x18u) < 0x80u) return;
        const uint16_t animation = sor1_r16(enemy + 8u);
        if (animation != 0u && animation != 2u) {
            state(thing, 0x0300u);
            return;
        }
        (void)once(thing, 2u);
        sor1_w32(thing + 0x1Cu, 0x00040000u);
    }
    const bool left = faces_left(enemy);
    if ((int16_t)(uint16_t)(x + (left ? 0xFFF8u : 0x18u)) > (int16_t)sor1_r16(thing + 0x10u)) return;
    if (sor1_r8(enemy + 0x30u) != 0x0Bu) {
        state(thing, 0x0100u);
    } else if (once(enemy, 4u)) {
        state(thing, 0x0200u);
    } else {
        (void)once(enemy, 8u);
        sor1_w16(thing + 0x10u, (uint16_t)(x + (left ? 0x0Fu : 0xFFF1u)));
        state(thing, 0x0400u);
    }
}

/* State 0. */
static void thing_starts(uint32_t thing) {
    uint16_t tile;
    const uint32_t animations = sor1_enemy_make(thing, &tile);
    sor1_state_next_0(thing, animations, tile & 0x0FFFu);
    sor1_w8(thing + 1u, (uint8_t)(sor1_r8(thing + 1u) | (sor1_r16(0xFFFF02u) == 4u ? 0x18u : 8u)));
    sor1_w16(thing + 0x0Cu, 0x0202u);
    sor1_w16(thing + 8u, (sor1_r8(target_of(thing) + 0x40u) & 0x10u) != 0u ? 0x1Cu : 0x18u);
    if (sor1_r8(thing + 0x40u) != 0u) state(thing, 0x0400u);
    else juggled(thing);
}

/* State 2: thrown high up, it comes down at the enemy's other hand after $20 frames out of
 * sight. */
static void thrown_up(uint32_t thing) {
    if (once(thing, 1u)) {
        sor1_w32(thing + 0x24u, 0xFFEA0000u);
        sor1_w8(thing + 0x50u, 0u);
    }
    if (sor1_r8(thing + 0x50u) == 0u) {
        const uint32_t enemy = target_of(thing);
        uint8_t kind;
        (void)sor1_fall(thing, &kind);
        const int16_t height = (int16_t)sor1_r16(thing + 0x18u);
        if (flag(thing, 2u)) {
            if ((int16_t)(uint16_t)(sor1_r16(enemy + 0x18u) - 0x40u) <= height)
                state(thing, (sor1_r8(enemy + 9u) & 0xFDu) == 0x14u ? 0x0400u : 0x0300u);
            return;
        }
        if (height > -0x14) return;
        (void)once(thing, 2u);
        sor1_w32(thing + 0x24u, 0u - sor1_r32(thing + 0x24u));
        sor1_w16(thing + 0x10u, (uint16_t)(sor1_r16(enemy + 0x10u) + (faces_left(enemy) ? 0x10u : 0xFFF0u)));
        sor1_w8(thing + 0x50u, 0x20u);
    }
    (void)counted(thing + 0x50u);
}

static void flies_to(uint32_t thing, uint16_t x, uint16_t z, uint16_t speed) {
    uint32_t speed_x, speed_z;
    sor1_speed_to(x, z, sor1_r16(thing + 0x10u), sor1_r16(thing + 0x14u), speed, &speed_x, &speed_z);
    sor1_w32(thing + 0x1Cu, speed_x);
    sor1_w32(thing + 0x20u, speed_z);
}

/* Struck back (flag 8 of +$31) it goes to the player that `by` is not; else it falls. */
static void bounces(uint32_t thing, uint32_t by) {
    if (flag(thing, 8u)) {
        const uint32_t player = by == 0xFFB800u ? 0xFFB880u : 0xFFB800u;
        sor1_w8(thing + 0x34u, 0x30u);
        flies_to(thing, sor1_r16(player + 0x10u), sor1_r16(player + 0x14u), 0x0400u);
        return;
    }
    frames_go(thing, true);
    sor1_w32(thing + 0x24u, 0xFFFB0000u);
    sor1_w32(thing + 0x1Cu, 0u - sor1_r32(thing + 0x1Cu));
    state(thing, 0x0300u);
}

/* Struck by a thing of a player (at +$52 of the other one) in state $48 or $49: the first
 * time it goes back to the side of the screen it came from, to a depth at random. */
static void struck_back(uint32_t thing) {
    const uint32_t other = other_of(thing);
    const uint32_t player = other == 0xFF0000u ? other : object_at(other + 0x52u);
    if ((player == 0xFFB800u || player == 0xFFB880u) && (sor1_r8(player + 0x30u) & 0xFEu) == 0x48u && once(thing, 8u)) {
        const uint16_t z = sor1_be16(sor1_data(0x01009Cu + (sor1_random() & 3u) * 2u, 2u));
        const bool left = (sor1_r8(thing + 0x1Cu) & 0x80u) != 0u;
        flies_to(thing, (uint16_t)(sor1_r16(0xFFE002u) + (left ? 0x0140u : 0u)), z, 0x0800u);
        return;
    }
    bounces(thing, player);
}

/* State 4: in the enemy's hand, then thrown at that one's frame 1. */
static void thrown_at(uint32_t thing) {
    const uint32_t enemy = target_of(thing);
    const bool left = faces_left(enemy);
    if (once(thing, 1u)) {
        frame(thing, 0u);
        frames_go(thing, false);
        (void)once(enemy, 0x10u);
        sor1_w16(thing + 0x14u, (uint16_t)(sor1_r16(enemy + 0x14u) - 1u));
        sor1_w16(thing + 0x18u, (uint16_t)(sor1_r16(enemy + 0x18u) - 0x40u));
        sor1_w8(thing + 9u, (uint8_t)((sor1_r8(thing + 9u) & 0xFDu) | (left ? 2u : 0u)));
        sor1_w16(thing + 0x10u, (uint16_t)(sor1_r16(enemy + 0x10u) + (left ? 0x10u : 0xFFF0u)));
    }
    if (!flag(thing, 2u)) {
        if (sor1_r8(enemy + 0x0Au) != 1u) {
            if ((sor1_r8(enemy + 9u) & 0xFDu) != 0x14u) struck_back(thing);
            return;
        }
        (void)once(thing, 2u);
        frames_go(thing, true);
        sor1_w16(thing + 0x18u, (uint16_t)(sor1_r16(thing + 0x18u) + 0x10u));
        sor1_w32(thing + 0x1Cu, left ? 0xFFF60000u : 0x000A0000u);
        sor1_w16(thing + 0x10u, (uint16_t)(sor1_r16(thing + 0x10u) + (left ? 0xFFD0u : 0x30u)));
    }
    const uint8_t touch = sor1_touch(thing);
    const uint32_t other = other_of(thing);
    if (touch == 0u) {
        flag_clear(thing, 0x10u);
    } else if (touch == 1u || once(thing, 0x10u)) {
        if (touch == 2u) {
            bounces(thing, other);
        } else if (touch == 5u) {
            struck_back(thing);
        } else {
            sor1_w8(other + 0x7Cu, 1u);
            sor1_w8(other + 0x7Du, 1u);
            sor1_w8(other + 0x56u, sor1_r8(thing + 0x34u));
            sor1_object_clear(thing);
        }
        return;
    }
    uint16_t height;
    if (sor1_ground_here(thing, &height) == 0u && sor1_near_screen(thing)) sor1_move_street(thing);
    else sor1_object_clear(thing);
}

/* @routine $00FC14
 * The thing of type $28 that an enemy of type $27 (+$42) throws, by its state (+$30). */
void sor1_enemy_thing(uint32_t thing) {
    uint8_t kind;
    switch (sor1_r8(thing + 0x30u)) {
    case 0: thing_starts(thing); return;
    case 1: juggled(thing); return;
    case 2: thrown_up(thing); return;
    case 3:
        sor1_move_street(thing);
        if (sor1_fall(thing, &kind)) sor1_object_clear(thing);
        return;
    case 4: thrown_at(thing); return;
    case 5: makes_two(thing); return;
    default: sor1_outside_slice(0x0103A2u); return;
    }
}
