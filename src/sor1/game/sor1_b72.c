/* Batch 72: the states that the enemies of the street share (struck, down, held, out), and the
 * enemy of type $20. */
#include "sor1_enemy.h"

/* An enemy in the air or on its back: it flies, comes down three times, and gets up (state 1) or,
 * with no strength, is out (state 6). */
static void flies(uint32_t enemy) {
    if (!flag(enemy, 4u)) {
        if ((sor1_r8(enemy + 1u) & 4u) != 0u && sor1_r8(enemy + 0x0Au) == 1u) frames_go(enemy, false);
        const uint32_t speed = sor1_r32(enemy + 0x1Cu);
        if (flag(enemy, 0x40u) && !flag(enemy, 8u))
            sor1_w32(enemy + 0x1Cu, (speed & 0x80000000u) != 0u ? speed + 0x5400u : speed - 0x5400u);
        sor1_step_x_stage(enemy);
        uint8_t kind;
        if (!sor1_fall(enemy, &kind)) return;
        sor1_ground_carry(enemy);
        const bool first = once(enemy, 8u);
        if (first || once(enemy, 0x10u)) {
            uint16_t down = sor1_r16(enemy + 0x24u);
            if (first) {
                if ((sor1_r16(enemy + 0x32u) & 0x8000u) != 0u) sor1_enemy_cry(enemy);
                frames_go(enemy, false);
                frame(enemy, 2u);
            }
            if (first && down >= 6u) down = 6u;
            if (!first || down == 6u) sor1_sound_queue(0xA3u);
            sor1_w16(enemy + 0x24u, negated((uint16_t)((down & 0xFF00u) | ((down - 1u) & 0xFFu))));
            const uint32_t along = sor1_r32(enemy + 0x1Cu);
            sor1_w32(enemy + 0x1Cu, (along & 0x80000000u) != 0u ? along + 0x4000u : along - 0x4000u);
            return;
        }
        sor1_list_leave(enemy);
        (void)once(enemy, 4u);
        sor1_w16(enemy + 0x0Cu, 0x1010u);
        if ((sor1_r16(enemy + 0x32u) & 0x8000u) != 0u) {
            state(enemy, 0x0600u);
            return;
        }
    }
    sor1_ground_carry(enemy);
    if ((sor1_r8(enemy + 1u) & 4u) == 0u) {
        if (sor1_r8(0xFFFA1Au) != 0u) return;
        sor1_w8(enemy + 0x0Du, (uint8_t)((sor1_random() & 3u) * 2u + 3u));
        frames_go(enemy, true);
    }
    if (sor1_r8(enemy + 0x0Au) == 4u) state(enemy, 0x0100u);
}

/* Thrown by a player: after +$50 frames or at the ground it turns away from its target and flies on. */
static void thrown(uint32_t enemy) {
    if (!counted(enemy + 0x50u)) {
        uint8_t kind;
        sor1_step_x_ground(enemy);
        if (!sor1_fall(enemy, &kind)) return;
        sor1_sound_queue(0xA3u);
    }
    (void)sor1_animation_face(enemy, 4u);
    turn(enemy);
    frame(enemy, 2u);
    sor1_w8(enemy + 0x4Au, 0u);
}

/* Knocked along the ground for 10 frames, then it flies on. */
static void knocked(uint32_t enemy) {
    if (once(enemy, 2u)) {
        frames_go(enemy, false);
        sor1_sound_queue(0xB2u);
        sor1_list_join(enemy);
        (void)sor1_animation_face_from(enemy, 4u);
        frame(enemy, 1u);
        sor1_w16(enemy + 0x1Cu, 0x0Au);
        sor1_w8(enemy + 0x50u, 0x0Au);
        if (!faces_left(enemy)) sor1_w32(enemy + 0x1Cu, 0u - sor1_r32(enemy + 0x1Cu));
    }
    sor1_step_x_ground(enemy);
    if (!counted(enemy + 0x50u)) return;
    const uint16_t speed = sor1_r16(enemy + 0x1Cu);
    sor1_w16(enemy + 0x1Cu, (uint16_t)((speed & 0x8000u) != 0u ? speed + 2u : speed - 2u));
    sor1_w8(enemy + 0x4Au, 0u);
}

/* @inside $00991A
 * An enemy knocked down (state 3, for some states 11 and 18 too), away from who did it. +$4A is
 * how: 0 it flies, 1 it is thrown, 2 it goes along the ground first. */
void sor1_enemy_down(uint32_t enemy) {
    if (once(enemy, 1u)) {
        const bool beaten = (sor1_r16(enemy + 0x32u) & 0x8000u) != 0u;
        sor1_w8(enemy + 0x4Au, 0u);
        sor1_sound_queue(0xB2u);
        sor1_w16(enemy + 0x1Cu, beaten ? 0x0Au : 7u);
        sor1_w16(enemy + 0x24u, 0xFFF7u);
        if (beaten) sor1_enemy_cry(enemy);
        sor1_w8(enemy + 0x48u, sor1_r8(enemy + 0x48u) & 0xFEu);
        frames_go(enemy, true);
        (void)once(enemy, 0x40u);
        if (!sor1_animation_face_from(enemy, 6u)) sor1_w16(enemy + 0x1Cu, negated(sor1_r16(enemy + 0x1Cu)));
    }
    switch (sor1_r8(enemy + 0x4Au)) {
    case 0: flies(enemy); return;
    case 1: thrown(enemy); return;
    case 2: knocked(enemy); return;
    default: sor1_outside_slice(0x009978u); return;
    }
}

/* +$4A of a struck enemy: 1 more than the character of a player that strikes in state $1C. */
static bool strong_blow(uint32_t enemy) {
    const uint32_t by = other_of(enemy);
    if ((sor1_r8(by + 0x30u) & 0xFEu) != 0x1Cu) return false;
    sor1_w8(enemy + 0x4Au, (uint8_t)(sor1_r8(by + 0x50u) + 1u));
    return true;
}

/* Struck on its feet: $18 frames from the last blow, 2 pixels back at each. */
static void struck(uint32_t enemy) {
    uint8_t touch = 1u;
    if (once(enemy, 2u)) {
        sor1_w8(enemy + 0x50u, 0x18u);
    } else {
        if (!flag(enemy, 8u)) frame(enemy, sor1_r8(enemy + 0x0Au) ^ 1u);
        touch = sor1_touch(enemy);
    }
    const uint32_t by = other_of(enemy);
    if (touch == 0u) {
        flag_clear(enemy, 0x20u);
    } else if (touch == 3u) {
        state(enemy, 0x0500u);
        return;
    } else if (touch == 5u) {
        state(enemy, sor1_r8(by) == 0x0Cu ? 0x0400u : 0x0300u);
        return;
    } else if (!once(enemy, 0x20u)) {
        sor1_w8(by + 0x7Cu, 0u);
    } else {
        sor1_sound_queue(0xB2u);
        const uint8_t marks = sor1_r8(enemy + 0x37u);
        if (weakened(enemy, by)) {
            state(enemy, 0x0300u);
            return;
        }
        sor1_w8(enemy + 0x37u, marks & 0xFEu);
        if ((marks & 1u) != 0u) {
            state(enemy, 0x0300u);
            return;
        }
        if (strong_blow(enemy)) {
            flag_clear(enemy, 2u);
            return;
        }
        sor1_w16(enemy + 0x10u, (uint16_t)(sor1_r16(enemy + 0x10u) + (faces_left(enemy) ? 2u : 0xFFFEu)));
        sor1_w8(enemy + 0x50u, 0x18u);
    }
    if (counted(enemy + 0x50u)) state(enemy, 0x0100u);
}

/* Struck up into the air by character 1's blow. */
static void struck_up(uint32_t enemy) {
    if (once(enemy, 2u)) {
        sor1_w16(enemy + 0x18u, (uint16_t)(sor1_r16(enemy + 0x18u) - 2u));
        frames_go(enemy, false);
        (void)sor1_animation_face_from(enemy, 4u);
        if (sor1_r32(enemy + 4u) == 0x0002402Cu) {
            (void)sor1_animation_face_from(enemy, 0x10u);
            frame(enemy, 2u);
        }
        sor1_w16(enemy + 0x24u, (sor1_r8(0xFFFB09u) & 1u) != 0u ? 0xFFF8u : 0xFFF5u);
    }
    const uint8_t touch = sor1_touch(enemy);
    if (touch == 3u) {
        state(enemy, 0x0500u);
        return;
    }
    if (touch == 0u) {
        flag_clear(enemy, 0x20u);
    } else if (once(enemy, 0x20u)) {
        const uint8_t marks = sor1_r8(enemy + 0x37u);
        sor1_w8(enemy + 0x37u, marks & 0xFEu);
        if ((marks & 1u) != 0u) {
            sor1_w16(enemy + 0x24u, 1u);
            state(enemy, 0x0301u);
            sor1_w8(enemy + 0x4Au, 2u);
            return;
        }
        flag_clear(enemy, 0x20u);
    }
    uint8_t kind;
    if (!sor1_fall(enemy, &kind)) return;
    sor1_w8(enemy + 0x50u, 0x0Cu);
    sor1_w8(enemy + 0x4Au, 0u);
    (void)sor1_animation_face_from(enemy, 0x10u);
    frame(enemy, 2u);
    (void)once(enemy, 8u);
}

/* @inside $009B36
 * State 2, struck: on its feet, or as a player's last blow of a row (+$4A) has it. */
void sor1_enemy_struck(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, false);
        (void)sor1_animation_face_from(enemy, 8u);
        sor1_w8(enemy + 0x4Au, 0u);
        (void)strong_blow(enemy);
    }
    switch (sor1_r8(enemy + 0x4Au)) {
    case 0: struck(enemy); return;
    case 1: case 3:
        (void)once(enemy, 2u);
        frame(enemy, 2u);
        sor1_w8(enemy + 0x4Au, 0u);
        sor1_w8(enemy + 0x50u, 0x18u);
        return;
    case 2: struck_up(enemy); return;
    default: sor1_outside_slice(0x009B80u); return;
    }
}

/* @inside $009D16
 * State 6, out: it is hidden and shown in turn seven times, then is counted out, and its worth goes to
 * the player that beat it. The original looks at the target (+$42) again and again when that is no
 * player either. */
void sor1_enemy_out(uint32_t enemy) {
    if (once(enemy, 1u)) {
        sor1_w8(enemy + 9u, (uint8_t)((sor1_r8(enemy + 9u) & 2u) | 4u));
        frame(enemy, 2u);
        frames_go(enemy, false);
        sor1_w16(enemy + 0x46u, 0x0810u);
        uint16_t by = sor1_r16(enemy + 0x3Eu);
        if (by >= 0xC900u) by = sor1_r16((0xFF0000u | by) + 0x52u);
        else if (by >= 0xB900u) by = sor1_r16((0xFF0000u | by) + 0x3Eu);
        if (by != 0xB800u && by != 0xB880u) by = sor1_r16(enemy + 0x42u);
        if (by == 0xB880u) sor1_w8(enemy + 0x39u, sor1_r8(enemy + 0x39u) | 0x80u);
    }
    sor1_ground_carry(enemy);
    if (!counted(enemy + 0x47u)) return;
    if (!counted(enemy + 0x46u)) {
        sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) ^ 1u);
        sor1_w8(enemy + 0x47u, 3u);
        return;
    }
    const uint16_t left = (uint16_t)(sor1_r16(0xFFFB1Eu) - 1u);
    const uint8_t wave = sor1_r8(0xFFFA05u);
    sor1_w16(0xFFFB1Eu, left);
    if ((wave & 4u) != 0u) {
        sor1_enemy_leave(enemy);
        if ((wave & 8u) != 0u && left == 0u && (wave & 0x40u) == 0u) {
            sor1_w8(0xFFFA05u, 0u);
            sor1_w16(0xFFFB14u, 0u);
        }
    }
    sor1_enemy_score(enemy);
    sor1_object_clear(enemy);
}

/* The other one that sor1_touch_other() has just found: `touch` 2 is a player. */
static uint32_t toucher(uint32_t enemy, uint8_t touch) {
    if (touch == 2u) return sor1_r16(enemy + 0x3Eu) == 0xB800u ? 0xFFB880u : 0xFFB800u;
    uint32_t at = 0xFFFB24u;
    while (sor1_r16(at) == 0u || sor1_object_touch(enemy, object_at(at)) == 0u) at += 2u;
    return object_at(at);
}

/* The other one's blow on a held enemy. */
static void held_struck(uint32_t enemy) {
    const uint8_t touch = sor1_touch_other(enemy);
    if (touch == 0u) {
        flag_clear(enemy, 0x10u);
        return;
    }
    if (!once(enemy, 0x10u)) return;
    sor1_w8(enemy + 0x50u, 0x0Cu);
    if (!weakened(enemy, toucher(enemy, touch))) return;
    sor1_w8(enemy + 0x37u, sor1_r8(enemy + 0x37u) | 2u);
    state(enemy, 0x0300u);
}

/* Whether the way an enemy is held is another than at the last call (+$4B). */
static bool held_new(uint32_t enemy, uint8_t way) {
    if (sor1_r8(enemy + 0x4Bu) == way) return false;
    sor1_w8(enemy + 0x4Bu, way);
    return true;
}

/* A held enemy is struck by its holder: it shakes for 10 frames. */
static void held_blow(uint32_t enemy, uint32_t holder, uint8_t way) {
    if (held_new(enemy, way)) {
        sor1_sound_queue(0xB2u);
        if (weakened(enemy, holder)) {
            sor1_w8(enemy + 0x37u, sor1_r8(enemy + 0x37u) | 2u);
            state(enemy, 0x0300u);
            return;
        }
        sor1_w8(enemy + 0x50u, 0x0Au);
        sor1_w8(enemy + 0x51u, 0u);
        (void)sor1_animation_face_from(enemy, 8u);
        frame(enemy, 2u);
    }
    sor1_w16(enemy + 0x10u, (uint16_t)(sor1_r16(holder + 0x10u) + (faces_left(holder) ? 0xFFE0u : 0x20u)));
    if (sor1_r8(enemy + 0x51u) != 0u) return;
    frame(enemy, sor1_r8(enemy + 0x0Au) ^ 1u);
    if (!counted(enemy + 0x50u)) return;
    sor1_w8(enemy + 0x51u, 1u);
    (void)sor1_animation_face_from(enemy, 0x10u);
}

/* The hold's last blow, at the holder's frame 1: it flies. */
static void held_last_blow(uint32_t enemy, uint32_t holder) {
    if (sor1_r8(holder + 0x0Au) != 1u) return;
    sor1_sound_queue(0xB2u);
    (void)weakened(enemy, holder);
    state(enemy, 0x0301u);
    sor1_w8(enemy + 0x4Bu, 0u);
    frames_go(enemy, false);
    sor1_w8(enemy + 0x4Au, 0u);
    sor1_w16(enemy + 0x1Cu, 3u);
    sor1_w32(enemy + 0x24u, 0xFFFB0000u);
    sor1_w8(enemy + 0x48u, sor1_r8(enemy + 0x48u) & 0xFEu);
    if (!sor1_animation_face_from(enemy, 6u)) sor1_w16(enemy + 0x1Cu, 0xFFFDu);
    frame(enemy, 2u);
}

/* The holder throws it: it goes with the holder's frames, then flies as a throw. */
static void held_throw(uint32_t enemy, uint32_t holder, uint8_t way) {
    if (held_new(enemy, way)) (void)sor1_animation_face_from(enemy, 0x10u);
    if (!sor1_held_follow(enemy, way == 8u ? 0x00A400u : 0x00A3E8u)) return;
    const bool strong = sor1_r8(holder + 0x50u) == 2u;
    uint32_t along = strong ? 0x00098000u : 0x00058000u, up = strong ? 0xFFFB0000u : 0xFFFA0000u;
    if (sor1_r16(0xFFFF02u) == 6u) {
        along = 0x00078000u;
        up = 0xFFF80000u;
    }
    sor1_w32(enemy + 0x1Cu, faces_left(enemy) ? 0u - along : along);
    sor1_w32(enemy + 0x24u, up);
    frame(enemy, 1u);
    sor1_w16(enemy + 0x32u, (uint16_t)(sor1_r16(enemy + 0x32u) - 4u));
    sor1_w8(enemy + 0x50u, 7u);
    sor1_list_join(enemy);
    frames_go(enemy, false);
    state(enemy, 0x0301u);
    sor1_w8(enemy + 0x4Bu, 0u);
    sor1_w8(enemy + 0x4Au, 1u);
}

/* The holder throws it down behind: with the holder's frames to the ground, 8 frames there,
 * then it flies. */
static void held_slam(uint32_t enemy, uint8_t way) {
    if (held_new(enemy, way)) {
        sor1_hold_place(enemy, 4u, way, 0u, 0xFFE4u);
        sor1_w8(enemy + 0x50u, 8u);
    }
    if (!flag(enemy, 0x10u)) {
        if (!sor1_held_follow(enemy, 0x00A416u)) return;
        (void)once(enemy, 0x10u);
        sor1_shake_start();
        sor1_sound_queue(0xA3u);
    }
    if (!counted(enemy + 0x50u)) return;
    sor1_list_join(enemy);
    sor1_w16(enemy + 0x32u, (uint16_t)(sor1_r16(enemy + 0x32u) - 5u));
    state(enemy, 0x0301u);
    sor1_w8(enemy + 0x4Bu, 0u);
    sor1_w8(enemy + 0x4Au, 0u);
    frames_go(enemy, false);
    sor1_w32(enemy + 0x1Cu, faces_left(enemy) ? 0x00048000u : 0xFFFB8000u);
    sor1_w32(enemy + 0x24u, 0xFFFA0000u);
    sor1_enemy_down(enemy);
}

/* @inside $00A04A
 * State 5, held by the player at +$3E, in the way that one's +$7D says; let go when bit 1 of its +$59 is
 * set. The original also shakes the enemy while +$50 counts, which sor1_hold_place() has just
 * cleared. */
void sor1_enemy_held(uint32_t enemy) {
    const uint32_t holder = other_of(enemy);
    const uint8_t way = sor1_r8(holder + 0x7Du);
    sor1_w8(enemy + 0x44u, 1u);
    switch ((sor1_r8(holder + 0x59u) & 2u) != 0u ? 0u : way) {
    case 0: case 11: case 12:
        state(enemy, 0x0100u);
        sor1_w8(enemy + 0x4Bu, 0u);
        return;
    case 1:
        sor1_hold_place(enemy, 0x10u, way, 2u, 0xFFE0u);
        held_struck(enemy);
        return;
    case 2:
        sor1_hold_place(enemy, 4u, way, 0u, 0xFFE4u);
        held_struck(enemy);
        return;
    case 3: held_blow(enemy, holder, way); return;
    case 4: held_last_blow(enemy, holder); return;
    case 5: case 7: case 8: held_throw(enemy, holder, way); return;
    case 6: held_slam(enemy, way); return;
    case 9: case 10:
        if (held_new(enemy, way)) {
            sor1_w8(enemy + 9u, (uint8_t)((sor1_r8(enemy + 9u) & 2u) | 0x10u));
            frame(enemy, 2u);
        }
        sor1_ground_carry(enemy);
        return;
    default: sor1_outside_slice(0x00A070u); return;
    }
}

/* Look about: turn every `frames` frames. */
static void look_about(uint32_t enemy, uint8_t frames) {
    if (!counted(enemy + 0x51u)) return;
    sor1_w8(enemy + 0x51u, frames);
    turn(enemy);
}

/* @inside $00A43E
 * State 4, waiting: $A0 frames, or, with bit 1 of +$31, until a player is in the game. While
 * the special attack is on ($FFFA1A) it comes down to the ground and stands as +$4A says. */
void sor1_enemy_waits(uint32_t enemy) {
    uint8_t kind;
    if (sor1_r8(0xFFFA1Au) == 0u) {
        if (flag(enemy, 2u)) {
            if (once(enemy, 1u)) frames_go(enemy, false);
            if (sor1_r8(0xFFFF18u) != 0u) state(enemy, 0x0100u);
            return;
        }
        if (once(enemy, 1u)) {
            frames_go(enemy, true);
            (void)sor1_animation_face(enemy, 0x0Cu);
            sor1_w8(enemy + 0x50u, 0xA0u);
        }
        if (hit_by(enemy) >= 0 && counted(enemy + 0x50u)) state(enemy, 0x0100u);
        return;
    }
    if (once(enemy, 1u)) {
        uint16_t height;
        const bool first = once(enemy, 2u);
        if (!first || sor1_ground_here(enemy, &height) == 0u) {
            if (first) {
                frames_go(enemy, false);
                (void)sor1_animation_face(enemy, 4u);
                frame(enemy, 1u);
            }
            if (!sor1_fall(enemy, &kind)) {
                flag_clear(enemy, 1u);
                return;
            }
        }
    }
    const uint8_t how = sor1_r8(enemy + 0x4Au);
    const bool start = once(enemy, 4u);
    switch (how) {
    case 0:
        if (start) {
            frames_go(enemy, false);
            (void)sor1_animation_face(enemy, 0x10u);
            frame(enemy, 2u);
            sor1_w8(enemy + 0x51u, 0x0Au);
        }
        look_about(enemy, 0x0Au);
        return;
    case 1: case 3:
        if (start) {
            frames_go(enemy, false);
            sor1_w16(enemy + 8u, 4u);
            frame(enemy, 3u);
        }
        return;
    case 2:
        if (start) {
            frames_go(enemy, true);
            (void)sor1_animation_face(enemy, 0u);
            sor1_w16(enemy + 0x0Cu, 0x0303u);
            sor1_w8(enemy + 0x51u, 8u);
        }
        look_about(enemy, 8u);
        return;
    default: sor1_outside_slice(0x00A4E0u); return;
    }
}

/* @inside $00933C
 * An enemy's state by its kind (the low half of +$40), from the words at `states`. */
void sor1_enemy_state_by_kind(uint32_t enemy, uint32_t states) {
    state(enemy, sor1_be16(sor1_data(states + (sor1_r8(enemy + 0x40u) & 0x0Fu) * 2u, 2u)));
}

/* An enemy's thing (+$6A) goes its own way: `how` in its +$51. */
static void let_go(uint32_t thing, uint8_t how) {
    sor1_w8(thing + 0x51u, how);
    sor1_w8(thing + 1u, sor1_r8(thing + 1u) & 0xF7u);
}

/* @inside $00D62A
 * State 6 of an enemy with a thing (+$6A): it drops it. */
void sor1_enemy_out_armed(uint32_t enemy) {
    if (!flag(enemy, 1u) && sor1_r16(enemy + 0x6Au) != 0u) let_go(object_at(enemy + 0x6Au), 2u);
    sor1_enemy_out(enemy);
}

/* @inside $00D948
 * State 3 of an enemy with a thing: it drops it and is of type $22 from then on. A type $20
 * with no strength drops it but keeps its type, else one of kind 1 keeps both: the state is 11 for
 * these. */
void sor1_enemy_down_armed(uint32_t enemy) {
    const bool beaten = (sor1_r16(enemy + 0x32u) & 0x8000u) != 0u;
    if (sor1_r8(enemy) == 0x20u && (beaten || sor1_r8(enemy + 0x40u) == 1u)) {
        sor1_w8(enemy + 0x30u, 0x0Bu);
        if (!beaten) {
            sor1_enemy_down(enemy);
            return;
        }
    } else {
        sor1_w8(enemy, 0x22u);
        sor1_w8(enemy + 0x40u, 0u);
        sor1_w8(enemy + 0x30u, 3u);
    }
    if (sor1_r16(enemy + 0x6Au) != 0u) {
        let_go(object_at(enemy + 0x6Au), 2u);
        sor1_w16(enemy + 0x6Au, 0u);
        sor1_w8(enemy + 0x48u, sor1_r8(enemy + 0x48u) & 0xF7u);
    }
    sor1_enemy_down(enemy);
}

/* State 12: it runs at its target, past it, and slows down. */
static void runs(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (!sor1_aim(enemy)) return;
        const uint8_t marks = sor1_r8(enemy + 0x48u);
        sor1_w8(enemy + 0x48u, marks | 8u);
        if ((marks & 8u) == 0u && !sor1_enemy_arm(enemy, 8u)) return;
        (void)sor1_animation_face(enemy, 0x38u);
        sor1_go_to_target(enemy, 0x0500u);
        frames_go(enemy, true);
        if (sor1_off_screen(enemy)) return;
    }
    const int8_t hit = hit_by(enemy);
    if (hit < 0) return;
    if (hit > 0) sor1_w8(other_of(enemy) + 0x7Du, 1u);
    uint32_t speed = sor1_r32(enemy + 0x1Cu);
    const bool left = (speed & 0x80000000u) != 0u;
    if (!flag(enemy, 2u)) {
        const int16_t to = (int16_t)sor1_r16(target_of(enemy) + 0x10u), x = (int16_t)sor1_r16(enemy + 0x10u);
        if (left ? to <= x : to >= x) {
            (void)sor1_enemy_walk(enemy);
            return;
        }
        (void)once(enemy, 2u);
        sor1_w16(enemy + 0x0Cu, 0x0606u);
    }
    speed = left ? speed + 0x3000u : speed - 0x3000u;
    sor1_w32(enemy + 0x1Cu, speed);
    if ((speed & 0x80000000u) != 0u) speed = 0u - speed;
    if ((int8_t)(speed >> 16) < 1) state(enemy, 0x0800u);
    else (void)sor1_enemy_walk(enemy);
}

/* State 13: it goes to its place by the target with its thing. */
static void comes_armed(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (!sor1_aim(enemy)) return;
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0x1Cu);
        sor1_w8(enemy + 0x0Du, 1u);
        sor1_w16(enemy + 0x64u, 0x0240u);
    }
    if ((sor1_r8(enemy + 0x48u) & 8u) == 0u && !sor1_enemy_arm(enemy, 8u)) return;
    if (hit_by(enemy) < 0) return;
    place(enemy);
    go_or(enemy, 0x0800u);
}

/* State 8: it stands for $18 frames, then strikes from near ($9), throws from far ($A), or
 * goes round when the target is not at its depth. */
static void stands(uint32_t enemy) {
    if (once(enemy, 1u)) {
        sor1_w8(enemy + 0x50u, 0x18u);
        frames_go(enemy, false);
        sor1_face_target(enemy);
    }
    if (hit_by(enemy) < 0 || !sor1_enemy_rest(enemy) || !counted(enemy + 0x50u)) return;
    if (sor1_r8(enemy + 0x40u) == 1u) {
        state(enemy, 0x0100u);
        return;
    }
    const uint32_t target = target_of(enemy);
    const uint16_t z = sor1_r16(enemy + 0x14u), to_z = sor1_r16(target + 0x14u);
    if ((int16_t)(uint16_t)(to_z - 8u) > (int16_t)(uint16_t)(z + 8u) ||
        (int16_t)(uint16_t)(to_z + 8u) < (int16_t)(uint16_t)(z - 8u)) {
        sor1_w16(enemy + 0x68u, negated(sor1_r16(enemy + 0x68u)));
        state(enemy, 0x0700u);
        return;
    }
    const bool near = (int16_t)between(enemy, target, 0x10u) < 0x60;
    if (!sor1_off_screen(enemy)) state(enemy, near ? 0x0900u : 0x0A00u);
}

/* State 9: it goes near and strikes with its thing. */
static void strikes(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, true);
        sor1_w16(enemy + 0x64u, 0x0300u);
    }
    const int8_t hit = hit_by(enemy);
    if (hit < 0) return;
    if (hit > 0) sor1_sound_queue(0xA5u);
    if (!flag(enemy, 2u)) {
        if (!sor1_target_meets(enemy, faces_left(enemy) ? 0x15u : 0x14u)) {
            sor1_place_beside(enemy, 0x20u);
            go_or(enemy, 0x0700u);
            return;
        }
        (void)once(enemy, 2u);
        (void)sor1_animation_face(enemy, 0x2Cu);
        sor1_w16(enemy + 0x0Cu, 0x0404u);
    }
    if (sor1_r8(enemy + 0x0Au) != 2u) return;
    if (sor1_target_meets(enemy, faces_left(enemy) ? 0x15u : 0x14u)) frame(enemy, 0u);
    else state(enemy, 0x0100u);
}

/* State 10: it throws its thing, at frame 1. */
static void throws_it(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0x28u);
    }
    if (hit_by(enemy) < 0) return;
    if (!flag(enemy, 2u)) {
        if (sor1_r8(enemy + 0x0Au) != 1u) return;
        (void)once(enemy, 2u);
        let_go(object_at(enemy + 0x6Au), 3u);
        sor1_w8(enemy + 0x48u, sor1_r8(enemy + 0x48u) & 0xF7u);
        sor1_sound_queue(0xA8u);
    }
    if (sor1_r8(enemy + 0x0Au) == 2u) state(enemy, 0x0100u);
}

/* @routine $00D606
 * An enemy of type $20, by its state (+$30): with a thing of type 8, to strike with and to
 * throw. */
void sor1_enemy_type_20(uint32_t enemy) {
    switch (sor1_r8(enemy + 0x30u)) {
    case 0: (void)sor1_enemy_start(enemy); return;
    case 1:
        chooses(enemy, 0x00D6BCu);
        return;
    case 2: sor1_enemy_struck(enemy); return;
    case 3: sor1_enemy_down_armed(enemy); return;
    case 4: sor1_enemy_waits(enemy); return;
    case 5: sor1_enemy_held(enemy); return;
    case 6: sor1_enemy_out_armed(enemy); return;
    case 7: sor1_enemy_around(enemy); return;
    case 8: stands(enemy); return;
    case 9: strikes(enemy); return;
    case 10: throws_it(enemy); return;
    case 11: sor1_enemy_down(enemy); return;
    case 12: runs(enemy); return;
    case 13: comes_armed(enemy); return;
    default: sor1_outside_slice(0x00D60Eu); return;
    }
}
