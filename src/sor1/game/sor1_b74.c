/* Batch 74: the enemies of types $24 and $25. */
#include "sor1_enemy.h"

/* State 1: it goes to its place by the target, for $60 frames at the most. */
static void seizer_comes(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, true);
        if (!sor1_aim(enemy)) return;
        (void)sor1_animation_face(enemy, 0u);
        sor1_w8(enemy + 0x0Du, 1u);
        sor1_w16(enemy + 0x64u, 0x0200u);
        sor1_w8(enemy + 0x50u, 0x60u);
    }
    if (counted(enemy + 0x50u)) {
        state(enemy, 0x0800u);
        return;
    }
    if (sor1_enemy_seizes(enemy)) return;
    sor1_face_target(enemy);
    place(enemy);
    go_or(enemy, 0x0A00u);
}

/* State 10: it goes to its place by the target, first in X (to flag 2 of +$31), then in depth. */
static void seizer_goes_round(uint32_t enemy) {
    if (once(enemy, 1u)) {
        uint16_t x = 0xE54Eu; /* the state's address: what D0 holds when there is no place */
        sor1_place_by_target(enemy, &x);
        const bool above = (int16_t)sor1_r16(enemy + 0x62u) > (int16_t)sor1_r16(enemy + 0x14u);
        sor1_w32(enemy + 0x1Cu, (int16_t)x > (int16_t)sor1_r16(enemy + 0x10u) ? 0x00028000u : 0xFFFD8000u);
        sor1_w32(enemy + 0x20u, above ? 0x00020000u : 0xFFFE0000u);
    }
    if (sor1_enemy_seizes(enemy)) return;
    if (!flag(enemy, 2u)) {
        if (!sor1_enemy_walk_x(enemy)) {
            const int16_t x = (int16_t)sor1_r16(enemy + 0x10u), to = (int16_t)sor1_r16(enemy + 0x60u);
            if ((sor1_r8(enemy + 0x1Cu) & 0x80u) != 0u ? x >= to : x < to) return;
        }
        (void)once(enemy, 2u);
    }
    if (sor1_enemy_walk_depth(enemy)) sor1_w16(enemy + 0x20u, negated(sor1_r16(enemy + 0x20u)));
    const uint16_t z = sor1_r16(enemy + 0x14u), to_z = sor1_r16(enemy + 0x62u);
    if ((sor1_r8(enemy + 0x20u) & 0x80u) != 0u ? z < to_z : z >= to_z) state(enemy, 0x0800u);
}

/* State 8: it stands for $18 frames, then goes to seize (9), or, for another kind than 0 with the target at
 * its depth, slides (11). */
static void seizer_stands(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (!sor1_on_screen(enemy)) {
            state(enemy, 0x0700u);
            return;
        }
        frames_go(enemy, false);
        sor1_w8(enemy + 0x50u, 0x18u);
    }
    if (sor1_enemy_seizes(enemy) || !sor1_enemy_rest(enemy)) return;
    const uint8_t now = target_state(enemy);
    if (now == 0x4Au || is_down(now)) {
        state(enemy, 0x0700u);
        return;
    }
    if (!counted(enemy + 0x50u)) return;
    uint16_t next = 0x0900u;
    if (sor1_target_distance(enemy) >= 0x00800000u) {
        next = 0x0100u;
    } else if (sor1_r8(enemy + 0x40u) != 0u) {
        const uint16_t above = (uint16_t)(sor1_r16(target_of(enemy) + 0x14u) - 8u), z = sor1_r16(enemy + 0x14u);
        if (above < z && (uint16_t)(above + 0x10u) >= z) next = 0x0B00u;
    }
    state(enemy, next);
}

/* State 9: it runs to the target, for $30 frames, to seize it. */
static void seizer_runs(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, true);
        sor1_w16(enemy + 0x0Cu, 0x0303u);
        sor1_w8(enemy + 0x50u, 0x30u);
        sor1_w16(enemy + 0x64u, 0x0380u);
    }
    if (sor1_enemy_seizes(enemy)) return;
    (void)counted(enemy + 0x50u);
    const uint8_t now = target_state(enemy);
    if ((sor1_r8(enemy + 0x50u) & 0x80u) != 0u || now == 0x5Cu || now == 0x4Au || now == 0x78u || now == 0x82u) {
        state(enemy, 0x0100u);
        return;
    }
    sor1_face_target(enemy);
    sor1_place_beside(enemy, 0u);
    go_or(enemy, 0x0100u);
}

/* State 12: it has seized the player at +$3E and throws that one to the middle of the screen (in
 * stage 7 to the right), at the last call of frame 0. Bit 2 of +$37 ends it, as frame 3 does. */
static void seizer_throws(uint32_t enemy) {
    const uint32_t player = other_of(enemy);
    if (once(enemy, 1u)) {
        sor1_w8(enemy + 0x37u, sor1_r8(enemy + 0x37u) & 0xFBu);
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0x14u);
        const bool left = sor1_r16(0xFFFF02u) != 6u &&
                          (int16_t)(uint16_t)(sor1_r16(0xFFE002u) + 0xA0u) <= (int16_t)sor1_r16(enemy + 0x10u);
        sor1_w8(enemy + 9u, (uint8_t)((sor1_r8(enemy + 9u) & 0xFDu) | (left ? 2u : 0u)));
        sor1_w8(player + 0x7Du, 2u);
        sor1_w8(player + 9u, (uint8_t)((sor1_r8(player + 9u) & 0xFDu) | (left ? 2u : 0u)));
        sor1_w8(player + 0x30u, (uint8_t)((sor1_r8(player + 0x30u) & 0xFEu) | (left ? 1u : 0u)));
        sor1_w16(player + 0x10u, (uint16_t)(sor1_r16(enemy + 0x10u) + (left ? 0x30u : 0xFFD0u)));
        sor1_w16(player + 0x14u, (uint16_t)(sor1_r16(enemy + 0x14u) - 1u));
    }
    const uint8_t marks = sor1_r8(enemy + 0x37u);
    sor1_w8(enemy + 0x37u, marks & 0xFBu);
    if ((marks & 4u) == 0u) {
        sor1_w8(enemy + 0x44u, 1u);
        if (sor1_r8(enemy + 0x0Du) == 1u) {
            if (once(enemy, 4u)) sor1_w8(player + 0x7Du, 6u);
            sor1_w8(player + 0x44u, 1u);
        }
        if (sor1_r8(enemy + 0x0Au) != 3u) return;
    }
    state(enemy, 0x0100u);
}

/* State 11: it slides at the target, slower and slower, for $1A frames. */
static void slides(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (!sor1_on_screen(enemy)) {
            state(enemy, 0x0700u);
            return;
        }
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0x18u);
        sor1_w8(enemy + 0x50u, 0x1Au);
    }
    if (!flag(enemy, 4u)) {
        const int8_t hit = hit_by(enemy);
        if (hit < 0) return;
        if (hit > 0) sor1_w8(other_of(enemy) + 0x7Du, 1u);
        if ((sor1_r8(enemy + 1u) & 4u) != 0u) {
            if (sor1_r8(enemy + 0x0Au) == 0u) return;
            sor1_sound_queue(0xB3u);
            frames_go(enemy, false);
            dash(enemy, 0x00070000u);
            sor1_w32(enemy + 0x20u, 0u);
        }
        const uint32_t speed = sor1_r32(enemy + 0x1Cu);
        sor1_w32(enemy + 0x1Cu, (speed & 0x80000000u) != 0u ? speed + 0x2800u : speed - 0x2800u);
        if (!counted(enemy + 0x50u)) {
            (void)sor1_enemy_walk(enemy);
            return;
        }
        (void)once(enemy, 4u);
        sor1_w8(enemy + 0x50u, 8u);
        frame(enemy, 3u);
    }
    if (counted(enemy + 0x50u)) state(enemy, 0x0100u);
}

/* State 13: it stands while the target is knocked into the air (state $5C). */
static void seizer_waits(uint32_t enemy) {
    if (once(enemy, 1u)) {
        (void)sor1_animation_face(enemy, 0u);
        frames_go(enemy, false);
    }
    if (target_state(enemy) != 0x5Cu) state(enemy, 0x0100u);
    else if (hit_by(enemy) >= 0) sor1_face_target(enemy);
}

/* @routine $00E4D2
 * An enemy of type $24, by its state (+$30): it seizes and throws players. */
void sor1_enemy_type_24(uint32_t enemy) {
    switch (sor1_r8(enemy + 0x30u)) {
    case 0: (void)sor1_enemy_start(enemy); return;
    case 1: seizer_comes(enemy); return;
    case 2: sor1_enemy_struck(enemy); return;
    case 3: sor1_enemy_down(enemy); return;
    case 4: sor1_enemy_waits(enemy); return;
    case 5: sor1_enemy_held(enemy); return;
    case 6: sor1_enemy_out(enemy); return;
    case 7: sor1_enemy_around(enemy); return;
    case 8: seizer_stands(enemy); return;
    case 9: seizer_runs(enemy); return;
    case 10: seizer_goes_round(enemy); return;
    case 11: slides(enemy); return;
    case 12: seizer_throws(enemy); return;
    case 13: seizer_waits(enemy); return;
    default: sor1_outside_slice(0x00E4DAu); return;
    }
}

/* State 19: it jumps up from below the street, or with bit 6 of +$40 comes down from above at an X at
 * random; on the ground it is of kind 0, in state 14. */
static void jumps_in(uint32_t enemy) {
    const bool above = (sor1_r8(enemy + 0x40u) & 0x40u) != 0u;
    if (once(enemy, 1u)) {
        sor1_w8(enemy + 0x48u, sor1_r8(enemy + 0x48u) | 0x80u);
        sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) & 0xEEu);
        sor1_w16(enemy + 0x14u, 0u);
        sor1_w16(enemy + 0x24u, 0xFFEDu);
        (void)sor1_animation_face(enemy, 0x1Cu);
        sor1_w16(enemy + 0x18u, (uint16_t)(sor1_r16(enemy + 0x18u) + 0x34u));
        if (above) {
            sor1_w16(enemy + 0x18u, 0xFFF0u);
            sor1_w16(enemy + 0x24u, 0u);
            sor1_w16(enemy + 0x10u, (uint16_t)((sor1_random() & 0x7Fu) + 0x0350u));
            sor1_w16(enemy + 0x14u, 4u);
        }
    }
    bool turns = above;
    if (!above) {
        if (!flag(enemy, 8u)) {
            const uint16_t off = (sor1_r8(enemy + 0x40u) & 0x20u) != 0u ? 0x80u : 0x0100u;
            if ((uint16_t)(sor1_r16(0xFFE002u) + off) < sor1_r16(enemy + 0x10u)) return;
            (void)once(enemy, 8u);
            frame(enemy, 5u);
            sor1_face_target(enemy);
        }
        turns = !flag(enemy, 2u) && (sor1_r8(enemy + 0x24u) & 0x80u) == 0u;
        if (turns) {
            (void)once(enemy, 2u);
            sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) | 0x14u);
        }
    }
    if (turns && (sor1_r8(enemy + 1u) & 4u) != 0u) {
        (void)once(enemy, 4u);
        if (sor1_r8(enemy + 0x0Au) == 5u) frames_go(enemy, false);
    }
    const uint32_t speed = sor1_r32(enemy + 0x24u) + 0x00012000u;
    sor1_w32(enemy + 0x24u, speed);
    sor1_move_height(enemy);
    if ((speed & 0x80000000u) != 0u) return;
    uint16_t height;
    sor1_w16(enemy + 0x14u, (uint16_t)(sor1_r16(enemy + 0x14u) + 2u));
    if (sor1_ground_here(enemy, &height) == 0u) return;
    sor1_w16(enemy + 0x18u, height);
    sor1_w8(enemy + 0x48u, sor1_r8(enemy + 0x48u) & 0x7Fu);
    sor1_sound_queue(0xA1u);
    sor1_w8(enemy + 0x40u, 0u);
    sor1_w32(enemy + 0x24u, 0u);
    state(enemy, 0x0E00u);
}

/* State 3: down (18), but one with bit 4 of +$40 may turn over in the air (16), by
 * the frame count ($FFFB09). */
static void jumper_down(uint32_t enemy) {
    sor1_w8(enemy + 0x30u, 0x12u);
    if ((sor1_r16(enemy + 0x32u) & 0x8000u) != 0u || flag(enemy, 1u) || (sor1_r8(enemy + 0x40u) & 0x10u) == 0u) return;
    if ((sor1_r8(0xFFFB09u) & 1u) != 0u) sor1_enemy_down(enemy);
    else state(enemy, 0x1000u);
}

/* State 16: it turns over in the air, lands, and in 6 frames jumps (11) or runs (14). */
static void turns_over(uint32_t enemy) {
    if (once(enemy, 1u)) {
        sor1_sound_queue(0xB2u);
        sor1_w16(enemy + 0x1Cu, 5u);
        sor1_w16(enemy + 0x24u, 0xFFF6u);
        frames_go(enemy, true);
        if (!sor1_animation_face_from(enemy, 6u)) sor1_w16(enemy + 0x1Cu, negated(sor1_r16(enemy + 0x1Cu)));
        sor1_w16(enemy + 0x0Cu, 0x0404u);
    }
    if (!flag(enemy, 4u)) {
        uint8_t kind;
        if (!flag(enemy, 2u) && sor1_r8(enemy + 0x0Au) == 2u) {
            (void)once(enemy, 2u);
            (void)sor1_animation_face(enemy, 0x20u);
        }
        sor1_step_x_ground(enemy);
        if (!sor1_fall(enemy, &kind)) return;
        (void)once(enemy, 4u);
        (void)sor1_animation_face(enemy, 4u);
        frame(enemy, 3u);
        frames_go(enemy, false);
        sor1_w8(enemy + 0x50u, 6u);
    }
    if (counted(enemy + 0x50u)) state(enemy, (sor1_r8(0xFFFB09u) & 1u) != 0u ? 0x0E02u : 0x0B00u);
}

/* State 17: it goes to its place by the target. */
static void jumper_comes(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, true);
        if (!sor1_aim(enemy)) return;
        (void)sor1_animation_face(enemy, 0u);
        sor1_w8(enemy + 0x0Du, 1u);
        sor1_w16(enemy + 0x64u, 0x0200u);
    }
    if (hit_by(enemy) < 0) return;
    sor1_face_target(enemy);
    place(enemy);
    go_or(enemy, 0x0800u);
}

/* @inside $00EB6E
 * State 10 of types $25 and $2A: a strike, then a jump back (12) at frame 3. */
void sor1_enemy_strikes_once(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (sor1_off_screen(enemy)) return;
        (void)sor1_animation_face(enemy, 0x14u);
        frames_go(enemy, true);
        sor1_w8(enemy + 0x48u, sor1_r8(enemy + 0x48u) & 0xFEu);
    }
    if (hit_by(enemy) >= 0 && sor1_r8(enemy + 0x0Au) == 3u) state(enemy, 0x0C04u);
}

/* @inside $00EBAC
 * State 13 of types $25 and $2A: a low jump at the target, within $30 pixels a strike where it
 * stands; then at random a jump back (12), a run (15, type $25 only) or state 1. */
void sor1_enemy_jumps_low(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (sor1_off_screen(enemy)) return;
        (void)sor1_aim(enemy);
        sor1_sound_queue(0xA0u);
        sor1_w32(enemy + 0x24u, 0xFFFD0000u);
        frames_go(enemy, false);
        (void)sor1_animation_face(enemy, 0x14u);
        dash(enemy, 0x00070000u);
        sor1_w8(enemy + 0x0Du, 1u);
        if ((int16_t)between(target_of(enemy), enemy, 0x10u) <= 0x30) {
            (void)once(enemy, 2u);
            frames_go(enemy, true);
            frame(enemy, 1u);
        }
    }
    if (hit_by(enemy) < 0) return;
    if (!flag(enemy, 2u)) {
        uint8_t kind;
        sor1_step_x_ground(enemy);
        if (!sor1_fall(enemy, &kind)) return;
        sor1_sound_queue(0xA1u);
        (void)once(enemy, 2u);
        frames_go(enemy, true);
    }
    if (sor1_r8(enemy + 0x0Au) != 3u) return;
    const uint32_t by = sor1_random() & 3u;
    state(enemy, by == 0u ? 0x0C04u : by == 1u && sor1_r8(enemy) == 0x25u ? 0x0F02u : 0x0100u);
}

/* State 8: it keeps its place by the target. It goes on when that one has walked another way
 * (+$54) 5 times, or it was there for $30 frames (9), or, for another kind than 0, when the target is $40 pixels
 * near (12). */
static void keeps_place(uint32_t enemy) {
    if (once(enemy, 1u)) {
        sor1_w8(enemy + 0x50u, 8u);
        (void)sor1_animation_face(enemy, 0u);
        sor1_w16(enemy + 0x54u, sor1_r16(target_of(enemy) + 0x1Cu));
        sor1_w8(enemy + 0x51u, 5u);
        sor1_w8(enemy + 0x52u, 0x30u);
    }
    if (hit_by(enemy) < 0) return;
    sor1_face_target(enemy);
    const uint32_t target = target_of(enemy);
    if (sor1_r8(enemy + 0x40u) != 0u && between(target, enemy, 0x10u) < 0x40u) {
        state(enemy, 0x0C00u);
        return;
    }
    const uint16_t speed = sor1_r16(target + 0x1Cu);
    if (speed != sor1_r16(enemy + 0x54u) && counted(enemy + 0x51u)) {
        state(enemy, 0x0900u);
        return;
    }
    sor1_w16(enemy + 0x54u, speed);
    place(enemy);
    if (sor1_go_to_place(enemy)) {
        if (counted(enemy + 0x52u)) {
            state(enemy, 0x0900u);
            return;
        }
        frames_go(enemy, false);
        sor1_w8(enemy + 0x50u, 8u);
        frame(enemy, 1u);
        sor1_w8(enemy + 0x0Du, 1u);
        return;
    }
    frames_go(enemy, true);
    (void)sor1_enemy_walk_depth(enemy);
    const uint8_t left = sor1_r8(enemy + 0x50u);
    if (left != 0u) {
        sor1_w8(enemy + 0x50u, (uint8_t)(left - 1u));
        return;
    }
    frames_go(enemy, true);
    (void)sor1_enemy_walk_x(enemy);
}

/* State 9: it goes past the target's depth, then runs (14, or 15 at random) or jumps (11). */
static void goes_past(uint32_t enemy) {
    const uint32_t target = target_of(enemy);
    if (once(enemy, 1u)) {
        if (sor1_off_screen(enemy)) return;
        frames_go(enemy, true);
        sor1_w8(enemy + 0x0Du, 1u);
        sor1_w32(enemy + 0x20u, sor1_r16(target + 0x14u) >= sor1_r16(enemy + 0x14u) ? 0x00040000u : 0xFFFC0000u);
    }
    if (hit_by(enemy) < 0) return;
    sor1_face_target(enemy);
    const bool above = sor1_r16(target + 0x14u) < sor1_r16(enemy + 0x14u);
    if (((sor1_r8(enemy + 0x20u) & 0x80u) != 0u) == above) {
        (void)sor1_enemy_walk_depth(enemy);
        return;
    }
    if ((sor1_random() & 7u) == 0u) state(enemy, 0x0F00u);
    else state(enemy, between(target, enemy, 0x10u) < 0x60u ? 0x0E00u : 0x0B00u);
}

/* @inside $00EDD8
 * State 11 of types $25 and $2A: a jump at the target. A blow in the air ends it, but not one
 * with +$7C 3. */
void sor1_enemy_jumps(uint32_t enemy) {
    if (once(enemy, 1u)) {
        sor1_sound_queue(0xA0u);
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0x18u);
        sor1_w32(enemy + 0x24u, 0xFFF60000u);
        dash(enemy, 0x000A0000u);
    }
    const int8_t hit = hit_by(enemy);
    const uint32_t other = other_of(enemy);
    if (hit > 0) {
        sor1_w8(other + 0x7Du, 1u);
    } else if (hit < 0) {
        if (sor1_r8(other + 0x7Cu) != 3u) {
            sor1_w8(other + 0x7Cu, 2u);
            state(enemy, 0x0300u);
            return;
        }
        sor1_w8(other + 0x7Cu, 0u);
        state(enemy, 0x0B01u);
    }
    if (sor1_r8(enemy + 0x0Au) == 1u) frames_go(enemy, false);
    uint8_t kind;
    sor1_step_x_ground(enemy);
    if (!sor1_fall(enemy, &kind)) return;
    sor1_sound_queue(0xA1u);
    state(enemy, flag(enemy, 0x80u) ? 0x0E00u : 0x0100u);
}

/* @inside $00EE8A
 * State 12 of types $25 and $2A: a high jump over the target, or, with flag 4 of +$31, back. */
void sor1_enemy_jumps_high(uint32_t enemy) {
    if (once(enemy, 1u)) {
        const bool back = flag(enemy, 4u);
        sor1_sound_queue(0xA0u);
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0x1Cu);
        sor1_w32(enemy + 0x24u, back ? 0xFFF20000u : 0xFFF00000u);
        dash(enemy, back ? 0xFFFD0000u : 0x00050000u);
    }
    if (sor1_r8(enemy + 0x0Au) == 5u) frames_go(enemy, false);
    uint8_t kind;
    sor1_step_x_ground(enemy);
    if (!sor1_fall(enemy, &kind)) return;
    sor1_sound_queue(0xA1u);
    sor1_w32(enemy + 0x24u, 0u);
    state(enemy, 0x0E00u);
}

/* @inside $00EF0A
 * State 14 of types $25 and $2A: a run at the target, to strike it (10), or to jump (13) when
 * it is near and at its depth; for $80 frames at the most. */
void sor1_enemy_runs_in(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0u);
        sor1_w16(enemy + 0x0Cu, 0x0301u);
        frame(enemy, 1u);
        sor1_w8(enemy + 0x50u, 0x80u);
    }
    if (counted(enemy + 0x50u)) {
        state(enemy, 0x0100u);
        return;
    }
    if (hit_by(enemy) < 0) return;
    const uint16_t speed = (sor1_r8(enemy + 0x40u) & 0x20u) != 0u ? 0x0300u : flag(enemy, 2u) ? 0x0580u : 0x0480u;
    sor1_go_by_target(enemy, 0x38u, speed);
    (void)sor1_enemy_walk(enemy);
    const uint32_t target = target_of(enemy);
    if (sor1_target_meets(enemy, faces_left(enemy) ? 7u : 6u)) state(enemy, 0x0A00u);
    else if (between(enemy, target, 0x14u) < 8u && between(enemy, target, 0x10u) < 0x48u) state(enemy, 0x0D00u);
}

/* State 15: it runs at the target and, $40 pixels from it or at once with flag 2 of +$31, back up the
 * street for 12 frames. */
static void runs_back(uint32_t enemy) {
    bool turn_back = false;
    if (once(enemy, 1u)) {
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0u);
        sor1_w16(enemy + 0x0Cu, 0x0401u);
        turn_back = flag(enemy, 2u);
    }
    if (!turn_back) {
        if (hit_by(enemy) < 0) return;
        if (flag(enemy, 2u)) {
            const uint8_t left = sor1_r8(enemy + 0x50u);
            if (left == 0u) {
                state(enemy, 0x0100u);
                return;
            }
            sor1_w8(enemy + 0x50u, (uint8_t)(left - 1u));
            (void)sor1_enemy_walk(enemy);
            return;
        }
        sor1_go_to_target(enemy, 0x0500u);
        (void)sor1_enemy_walk(enemy);
        if (between(target_of(enemy), enemy, 0x10u) >= 0x40u) return;
        (void)once(enemy, 2u);
    }
    sor1_w32(enemy + 0x1Cu, 0u - sor1_r32(enemy + 0x1Cu));
    sor1_w8(enemy + 0x50u, 0x0Cu);
    sor1_w32(enemy + 0x20u, 0xFFFE0000u);
}

/* @routine $00E8F0
 * An enemy of type $25, by its state (+$30): it jumps. */
void sor1_enemy_type_25(uint32_t enemy) {
    switch (sor1_r8(enemy + 0x30u)) {
    case 0: starts(enemy, 3u); return;
    case 1: sor1_enemy_state_by_kind(enemy, 0x00E94Au); return;
    case 2: sor1_enemy_struck(enemy); return;
    case 3: jumper_down(enemy); return;
    case 4: sor1_enemy_waits(enemy); return;
    case 5: sor1_enemy_held(enemy); return;
    case 6: sor1_enemy_out(enemy); return;
    case 7: sor1_enemy_around(enemy); return;
    case 8: keeps_place(enemy); return;
    case 9: goes_past(enemy); return;
    case 10: sor1_enemy_strikes_once(enemy); return;
    case 11: sor1_enemy_jumps(enemy); return;
    case 12: sor1_enemy_jumps_high(enemy); return;
    case 13: sor1_enemy_jumps_low(enemy); return;
    case 14: sor1_enemy_runs_in(enemy); return;
    case 15: runs_back(enemy); return;
    case 16: turns_over(enemy); return;
    case 17: jumper_comes(enemy); return;
    case 18: sor1_enemy_down(enemy); return;
    case 19: jumps_in(enemy); return;
    default: sor1_outside_slice(0x00E8F8u); return;
    }
}
