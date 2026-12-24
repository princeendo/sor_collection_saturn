/* Batch 73: the enemies of types $21, $22, $23 and $26. */
#include "sor1_enemy.h"

/* Whether an enemy is at its target's depth, to $20 pixels. */
static bool at_depth(uint32_t enemy) {
    const uint16_t z = sor1_r16(enemy + 0x14u), to = sor1_r16(target_of(enemy) + 0x14u);
    return (int16_t)(uint16_t)(to - 0x10u) <= (int16_t)(uint16_t)(z + 0x10u) &&
           (int16_t)(uint16_t)(to + 0x10u) > (int16_t)(uint16_t)(z - 0x10u);
}

/* Its animation `offset`, 4 further for one of another kind. */
static void armed_animation(uint32_t enemy, uint16_t offset) {
    (void)sor1_animation_face(enemy, sor1_r8(enemy + 0x40u) != 0u ? (uint16_t)(offset + 4u) : offset);
}

/* States 1 and 10: it goes to its place by the target; it gets its thing first. */
static void striker_comes(uint32_t enemy) {
    if (once(enemy, 1u)) {
        sor1_w16(enemy + 0x64u, 0x0280u);
        frames_go(enemy, true);
        if (!sor1_aim(enemy)) return;
        armed_animation(enemy, 0x20u);
        sor1_w8(enemy + 0x0Du, 1u);
    }
    const uint8_t type = sor1_r8(enemy + 0x40u) != 0u ? 0x0Bu : 0x0Au;
    if ((sor1_r8(enemy + 0x48u) & 8u) == 0u && !sor1_enemy_arm(enemy, type)) return;
    if (hit_by(enemy) < 0) return;
    place(enemy);
    go_or(enemy, 0x0800u);
}

/* State 8: it stands for $10 frames, then goes on (12), or round (7) by its X when the target is not
 * at its depth. */
static void striker_stands(uint32_t enemy) {
    if (once(enemy, 1u)) {
        armed_animation(enemy, 0x20u);
        frame(enemy, 1u);
        sor1_w8(enemy + 0x50u, 0x10u);
        frames_go(enemy, false);
    }
    if (hit_by(enemy) < 0 || !sor1_enemy_rest(enemy) || !counted(enemy + 0x50u)) return;
    uint16_t next = 0x0C00u;
    if (!at_depth(enemy)) {
        sor1_w16(enemy + 0x68u, negated(sor1_r16(enemy + 0x68u)));
        if ((sor1_r8(enemy + 0x10u) & 1u) != 0u) next = 0x0700u;
    }
    state(enemy, next);
}

/* State 9: it strikes with its thing. */
static void striker_strikes(uint32_t enemy) {
    if (once(enemy, 1u)) {
        armed_animation(enemy, 0x30u);
        frames_go(enemy, true);
        sor1_w16(enemy + 0x0Cu, 0x0303u);
    }
    if (hit_by(enemy) < 0) return;
    const uint8_t now = sor1_r8(enemy + 0x0Au);
    if (now == 1u && once(enemy, 2u)) sor1_sound_queue(0xA7u);
    if (now == 5u) state(enemy, 0x0100u);
}

/* State 12: it runs to $40 pixels from the target, for $30 frames. */
static void striker_runs(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, true);
        sor1_w16(enemy + 0x0Cu, 0x0303u);
        sor1_w8(enemy + 0x50u, 0x30u);
        sor1_w16(enemy + 0x64u, 0x0380u);
    }
    if (hit_by(enemy) < 0) return;
    (void)counted(enemy + 0x50u);
    if ((sor1_r8(enemy + 0x50u) & 0x80u) != 0u) {
        state(enemy, 0x0100u);
        return;
    }
    sor1_face_target(enemy);
    sor1_place_beside(enemy, 0x40u);
    if (!sor1_go_to_place(enemy)) (void)sor1_enemy_walk(enemy);
    else if (!sor1_off_screen(enemy)) state(enemy, 0x0900u);
}

/* @routine $00E326
 * An enemy of type $23, by its state (+$30): with a thing of type $A, or $B for another kind
 * than 0, that it strikes with and keeps. */
void sor1_enemy_type_23(uint32_t enemy) {
    switch (sor1_r8(enemy + 0x30u)) {
    case 0: (void)sor1_enemy_start(enemy); return;
    case 1: case 10: striker_comes(enemy); return;
    case 2: sor1_enemy_struck(enemy); return;
    case 3: sor1_enemy_down_armed(enemy); return;
    case 4: sor1_enemy_waits(enemy); return;
    case 5: sor1_enemy_held(enemy); return;
    case 6: sor1_enemy_out_armed(enemy); return;
    case 7: sor1_enemy_around(enemy); return;
    case 8: striker_stands(enemy); return;
    case 9: striker_strikes(enemy); return;
    case 11: sor1_enemy_down(enemy); return;
    case 12: striker_runs(enemy); return;
    default: sor1_outside_slice(0x00E32Eu); return;
    }
}

/* Whether an enemy is behind its target's back. */
static bool behind_target(uint32_t enemy) {
    const uint32_t target = target_of(enemy);
    return faces_left(target) == ((int16_t)sor1_r16(enemy + 0x10u) > (int16_t)sor1_r16(target + 0x10u));
}

/* Whether a player stands or walks with somebody at its back (states $7A to $7F). */
static bool is_seized(uint32_t player) {
    const uint8_t now = sor1_r8(player + 0x30u) & 0xFEu;
    return now == 0x7Au || now == 0x7Cu || now == 0x7Eu;
}

/* State 1: it goes to its place by the target for $50 frames at the most. */
static void holder_comes(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (!sor1_aim(enemy)) return;
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0u);
        sor1_w16(enemy + 0x64u, 0x0200u);
        sor1_w8(enemy + 0x0Du, 1u);
        sor1_w8(enemy + 0x50u, 0x50u);
    }
    if (counted(enemy + 0x50u)) {
        state(enemy, 0x0C00u);
        return;
    }
    if (hit_by(enemy) < 0) return;
    place(enemy);
    sor1_face_target(enemy);
    go_or(enemy, 0x0C00u);
}

/* State 12: it stands at its place by the target until that one turns its back (8), $28 frames at
 * the most. */
static void holder_stands(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, false);
        sor1_w8(enemy + 0x50u, 0x28u);
    }
    if (hit_by(enemy) < 0 || !sor1_enemy_rest(enemy)) return;
    place(enemy);
    if (!sor1_go_to_place(enemy) || counted(enemy + 0x50u)) {
        state(enemy, sor1_r8(enemy + 0x40u) == 1u ? 0x0B00u : 0x0700u);
    } else if (behind_target(enemy)) {
        frames_go(enemy, true);
        state(enemy, 0x0800u);
    }
}

/* State 8: it runs at the target's back, to hold it (9) or, when that one holds somebody or is
 * held already, to strike it and stand again (12). */
static void holder_runs(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (!sor1_aim(enemy)) return;
        sor1_w8(enemy + 0x0Cu, 3u);
        sor1_w16(enemy + 0x64u, 0x0480u);
    }
    if (!behind_target(enemy)) {
        state(enemy, 0x0100u);
        return;
    }
    sor1_w8(enemy + 2u, 0x1Eu);
    const int8_t hit = hit_by(enemy);
    if (hit < 0) return;
    if (hit == 0) {
        sor1_place_beside(enemy, 0u);
        go_or(enemy, 0x0100u);
        return;
    }
    const uint32_t player = other_of(enemy);
    const bool free = sor1_r16(player + 0x4Cu) == 0u && !is_seized(player);
    sor1_w8(player + 0x7Du, free ? 3u : 1u);
    state(enemy, free ? 0x0900u : 0x0C00u);
}

/* State 9: it holds the player at +$3E, which moves with it, until that one is in another
 * state. A blow on the enemy frees the player (+$7D 5); +$7D 8 is a throw by the player. */
static void holder_holds(uint32_t enemy) {
    if (once(enemy, 1u)) {
        sor1_w16(enemy + 0x5Au, sor1_r16(enemy + 0x3Eu));
        frames_go(enemy, false);
        sor1_w32(enemy + 0x1Cu, 0u);
        sor1_w32(enemy + 0x20u, 0u);
    }
    sor1_w8(enemy + 0x44u, 1u);
    const uint32_t player = other_of(enemy);
    const uint16_t ahead = sor1_data(0x00DBC8u + sor1_r8(player + 0x50u), 1u)[0];
    const bool left = faces_left(player);
    sor1_w16(enemy + 8u, left ? 0x1Au : 0x18u);
    frame(enemy, 0u);
    sor1_place_copy(enemy, player);
    sor1_w16(player + 0x10u, (uint16_t)(sor1_r16(player + 0x10u) + (left ? negated(ahead) : ahead)));
    sor1_w16(player + 0x14u, (uint16_t)(sor1_r16(player + 0x14u) - 1u));
    if (!is_seized(player)) {
        state(enemy, 0x0100u);
    } else if (hit_by(enemy) < 0) {
        sor1_w8(object_at(enemy + 0x5Au) + 0x7Du, 5u);
    } else {
        (void)sor1_enemy_walk(enemy);
        if (sor1_r8(other_of(enemy) + 0x7Du) != 8u) return;
        state(enemy, 0x0500u);
        sor1_enemy_held(enemy);
    }
}

/* @inside $00E190
 * State 10 of some enemies: a strike, at frame 6, that goes on only with the target in reach. */
void sor1_enemy_strikes(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (sor1_off_screen(enemy)) return;
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0x14u);
        if (flag(enemy, 4u)) sor1_w16(enemy + 0x0Cu, 0x0404u);
    }
    const int8_t hit = hit_by(enemy);
    if (hit < 0) return;
    const uint8_t now = sor1_r8(enemy + 0x0Au);
    if (hit > 0) {
        if (now >= 7u) {
            sor1_w8(other_of(enemy) + 0x7Du, 1u);
            return;
        }
    } else if (now == 6u && once(enemy, 2u) && !sor1_target_meets(enemy, faces_left(enemy) ? 0x3Fu : 0x3Eu)) {
        state(enemy, 0x0100u);
        return;
    }
    if (now == 9u) state(enemy, 0x0100u);
}

/* @inside $00E124
 * State 11 or 9 of some enemies: it runs to $20 pixels from the target, for $30 frames. */
void sor1_enemy_runs(uint32_t enemy) {
    if (once(enemy, 1u)) {
        (void)sor1_animation_face(enemy, 0u);
        frames_go(enemy, true);
        sor1_w16(enemy + 0x0Cu, 0x0301u);
        sor1_w8(enemy + 0x48u, sor1_r8(enemy + 0x48u) & 0xFEu);
        sor1_w8(enemy + 0x50u, 0x30u);
        sor1_w16(enemy + 0x64u, (sor1_r8(enemy + 0x40u) & 0x20u) != 0u ? 0x0300u : 0x0480u);
    }
    if (hit_by(enemy) < 0) return;
    if (counted(enemy + 0x50u)) {
        state(enemy, 0x0100u);
        return;
    }
    sor1_place_beside(enemy, 0x20u);
    if (sor1_go_to_place(enemy)) {
        state(enemy, 0x0700u);
        return;
    }
    (void)sor1_enemy_walk(enemy);
    (void)sor1_enemy_reaches(enemy);
}

/* @routine $00D99A
 * An enemy of type $21, by its state (+$30): it holds a player from behind. */
void sor1_enemy_type_21(uint32_t enemy) {
    switch (sor1_r8(enemy + 0x30u)) {
    case 0: (void)sor1_enemy_start(enemy); return;
    case 1: holder_comes(enemy); return;
    case 2: sor1_enemy_struck(enemy); return;
    case 3: sor1_enemy_down(enemy); return;
    case 4: sor1_enemy_waits(enemy); return;
    case 5: sor1_enemy_held(enemy); return;
    case 6: sor1_enemy_out(enemy); return;
    case 7: sor1_enemy_around(enemy); return;
    case 8: holder_runs(enemy); return;
    case 9: holder_holds(enemy); return;
    case 10: sor1_enemy_strikes(enemy); return;
    case 11: sor1_enemy_runs(enemy); return;
    case 12: holder_stands(enemy); return;
    default: sor1_outside_slice(0x00D9A2u); return;
    }
}

/* @inside $00DDE6
 * An enemy in the object of type $54 that it makes. When flag 4 of +$31 is set, it falls to the
 * ground: state 1, of kind 0. */
void sor1_enemy_hidden(uint32_t enemy) {
    if (once(enemy, 1u)) {
        uint32_t cover;
        sor1_w8(enemy + 0x48u, sor1_r8(enemy + 0x48u) | 0x80u);
        (void)sor1_animation_face(enemy, 0u);
        sor1_w16(enemy + 8u, 2u);
        sor1_w16(enemy + 0x14u, 0u);
        (void)sor1_enemy_free(&cover);
        sor1_w8(cover, 0x54u);
        sor1_place_copy(enemy, cover);
        sor1_w16(cover + 0x14u, (uint16_t)(sor1_r16(cover + 0x14u) + 1u));
        sor1_w16(cover + 0x3Eu, (uint16_t)enemy);
        sor1_w16(enemy + 0x10u, (uint16_t)(sor1_r16(enemy + 0x10u) + 0x20u));
        sor1_w16(enemy + 0x18u, (uint16_t)(sor1_r16(enemy + 0x18u) - 0x12u));
        sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) | 0x40u);
    }
    if (!flag(enemy, 4u)) return;
    if (once(enemy, 8u)) {
        sor1_w16(enemy + 0x24u, 1u);
        frames_go(enemy, true);
        sor1_w8(enemy + 0x48u, sor1_r8(enemy + 0x48u) & 0x7Fu);
        sor1_w16(enemy + 0x14u, 3u);
    }
    uint16_t height;
    sor1_move_height(enemy);
    if (sor1_ground_here(enemy, &height) == 0u) return;
    sor1_w16(enemy + 0x18u, height);
    sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) & 0xBFu);
    sor1_w8(enemy + 0x40u, 0u);
    state(enemy, 0x0100u);
}

/* State 18: it lies until the target is near, $80 frames at the most. */
static void lies(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, false);
        (void)sor1_animation_face(enemy, 4u);
        frame(enemy, 3u);
        sor1_w8(enemy + 0x50u, 0x80u);
    }
    (void)sor1_aim(enemy);
    if (!counted(enemy + 0x50u) && between(target_of(enemy), enemy, 0x10u) >= 0x50u) return;
    state(enemy, 0x0100u);
    sor1_w8(enemy + 0x40u, 0u);
}

/* State 16: it runs to $20 pixels from the target. */
static void puncher_runs(uint32_t enemy) {
    if (once(enemy, 1u)) {
        frames_go(enemy, true);
        sor1_w16(enemy + 0x68u, 0u);
        (void)sor1_animation_face(enemy, 0u);
        sor1_w16(enemy + 0x0Cu, 0x0301u);
        sor1_w16(enemy + 0x66u, 0x20u);
        sor1_w16(enemy + 0x64u, 0x0500u);
    }
    if (hit_by(enemy) < 0) return;
    place(enemy);
    go_or(enemy, 0x1100u);
}

/* State 17: three strikes in a row, until one meets. */
static void strikes_on(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (sor1_off_screen(enemy)) return;
        (void)sor1_animation_face(enemy, 0x14u);
        sor1_w16(enemy + 0x0Cu, 0x0303u);
        sor1_w8(enemy + 0x50u, 3u);
    }
    const int8_t hit = hit_by(enemy);
    if (hit < 0) return;
    if (hit == 0) {
        if (sor1_r8(enemy + 0x0Au) != 6u) return;
        frame(enemy, 0u);
        if (!counted(enemy + 0x50u)) return;
    }
    state(enemy, 0x0100u);
}

/* State 15: it goes to its side of the screen and waits there, $60 frames, for the target to
 * come near (7), or to be busy (16). */
static void keeps_away(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (!sor1_aim(enemy)) return;
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0u);
        sor1_w16(enemy + 0x64u, 0x0400u);
        sor1_w8(enemy + 0x50u, 0x60u);
    }
    if (hit_by(enemy) < 0) return;
    const uint32_t target = target_of(enemy);
    const uint16_t side = (int16_t)sor1_r16(target + 0x10u) >= (int16_t)sor1_r16(enemy + 0x10u) ? 0x10u : 0x0130u;
    sor1_w16(enemy + 0x60u, (uint16_t)(side + sor1_r16(0xFFE002u)));
    sor1_w16(enemy + 0x62u, 0x10u);
    sor1_face_target(enemy);
    if (!sor1_go_to_place(enemy)) {
        frames_go(enemy, true);
        (void)sor1_enemy_walk(enemy);
        return;
    }
    frame(enemy, 1u);
    sor1_w8(enemy + 0x0Du, 1u);
    const uint8_t now = target_state(enemy);
    if (between(target, enemy, 0x10u) < 0x58u) {
        state(enemy, 0x0700u);
    } else if (now == 0x5Cu || now == 0x7Au || now == 4u) {
        state(enemy, 0x1000u);
    } else {
        frames_go(enemy, false);
        if (counted(enemy + 0x50u)) state(enemy, 0x0A04u);
    }
}

/* State 14: it goes to its place by the target, for $50 frames at the most. */
static void puncher_comes(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (!sor1_aim(enemy)) return;
        sor1_w8(enemy + 0x50u, 0x50u);
        sor1_w16(enemy + 0x64u, 0x0280u);
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0u);
        frame(enemy, 1u);
        sor1_w8(enemy + 0x0Du, 1u);
    }
    if (hit_by(enemy) < 0) return;
    if (counted(enemy + 0x50u)) {
        state(enemy, 0x0C00u);
        return;
    }
    place(enemy);
    go_or(enemy, 0x0B00u);
}

/* State 8: it stands for $10 frames; with the target at its depth it runs at it (9). */
static void puncher_stands(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (sor1_off_screen(enemy)) return;
        (void)sor1_animation_face(enemy, 0u);
        frame(enemy, 1u);
        sor1_w8(enemy + 0x50u, 0x10u);
        frames_go(enemy, false);
    }
    if (hit_by(enemy) < 0 || sor1_enemy_near(enemy) || !sor1_enemy_rest(enemy) || !counted(enemy + 0x50u)) return;
    state(enemy, at_depth(enemy) ? 0x0900u : 0x0100u);
}

/* State 12: it stands for a time by the frame count ($FFFB09). */
static void puncher_rests(uint32_t enemy) {
    if (once(enemy, 1u)) {
        (void)sor1_animation_face(enemy, 0u);
        frame(enemy, 1u);
        frames_go(enemy, false);
        sor1_w8(enemy + 0x50u, sor1_data(0x00E322u + (sor1_r8(0xFFFB09u) & 3u), 1u)[0]);
    }
    if (hit_by(enemy) < 0 || sor1_enemy_near(enemy)) return;
    if (counted(enemy + 0x50u)) state(enemy, 0x0B00u);
}

/* @routine $00DD78
 * An enemy of type $22, or $32, by its state (+$30). */
void sor1_enemy_type_22(uint32_t enemy) {
    switch (sor1_r8(enemy + 0x30u)) {
    case 0: starts(enemy, 4u); return;
    case 1: chooses(enemy, 0x00DDDAu); return;
    case 2: sor1_enemy_struck(enemy); return;
    case 3: sor1_enemy_down(enemy); return;
    case 4: sor1_enemy_waits(enemy); return;
    case 5: sor1_enemy_held(enemy); return;
    case 6: sor1_enemy_out(enemy); return;
    case 7: case 13: sor1_enemy_around(enemy); return;
    case 8: puncher_stands(enemy); return;
    case 9: sor1_enemy_runs(enemy); return;
    case 10: sor1_enemy_strikes(enemy); return;
    case 11: sor1_enemy_go(enemy); return;
    case 12: puncher_rests(enemy); return;
    case 14: puncher_comes(enemy); return;
    case 15: keeps_away(enemy); return;
    case 16: puncher_runs(enemy); return;
    case 17: strikes_on(enemy); return;
    case 18: lies(enemy); return;
    case 19: sor1_enemy_hidden(enemy); return;
    default: sor1_outside_slice(0x00DD80u); return;
    }
}

/* State 12, and 2 for one with bit 4 of +$40: down for $80 frames, or until the one that did it
 * is $50 pixels away; then it strikes (8). */
static void kneels(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (weakened(enemy, other_of(enemy))) {
            state(enemy, 0x0300u);
            return;
        }
        sor1_sound_queue(0xD5u);
        (void)sor1_animation_face(enemy, 4u);
        frame(enemy, 3u);
        frames_go(enemy, false);
        sor1_w8(enemy + 0x50u, 0x80u);
    }
    if (!counted(enemy + 0x50u) && (!sor1_enemy_rest(enemy) || between(other_of(enemy), enemy, 0x10u) < 0x50u)) return;
    state(enemy, 0x0804u);
}

/* State 9: it comes, and strikes (8) once its place by the target was reached for $50 frames, or at the
 * second call that finds it and the target facing the same way with bit 1 of +$52 set. +$52 also counts
 * down from $50, and facing apart sets the bit again: so the count may never end, and it sets the bit too. */
static void kicker_comes(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (!sor1_aim(enemy)) return;
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0u);
        sor1_w8(enemy + 0x0Du, 1u);
        sor1_w16(enemy + 0x64u, 0x0180u);
        sor1_w8(enemy + 0x50u, 2u);
        sor1_w8(enemy + 0x51u, 0x50u);
        sor1_w8(enemy + 0x52u, 0x50u);
    }
    if (counted(enemy + 0x52u)) {
        state(enemy, 0x0700u);
        return;
    }
    if (hit_by(enemy) < 0) return;
    if (!sor1_near_screen(enemy)) {
        state(enemy, 0x0700u);
        return;
    }
    const uint8_t left = sor1_r8(enemy + 0x52u);
    if ((sor1_r16(target_of(enemy) + 8u) & 2u) != sor1_r16(enemy + 8u)) {
        sor1_w8(enemy + 0x52u, left | 2u);
    } else {
        sor1_w8(enemy + 0x52u, left & 0xFDu);
        if ((left & 2u) != 0u && counted(enemy + 0x50u)) {
            state(enemy, 0x0800u);
            return;
        }
    }
    place(enemy);
    sor1_face_target(enemy);
    if (!sor1_go_to_place(enemy)) {
        frames_go(enemy, true);
        (void)sor1_enemy_walk(enemy);
        return;
    }
    sor1_w8(enemy + 0x0Du, 1u);
    frames_go(enemy, false);
    if (counted(enemy + 0x51u)) state(enemy, 0x0800u);
}

/* Go to the target and kick: whether that is over. With flag 4 of +$31 it is three times. */
static bool kick(uint32_t enemy) {
    if (!flag(enemy, 2u)) {
        if (!sor1_target_meets(enemy, faces_left(enemy) ? 0x23u : 0x22u)) {
            sor1_place_beside(enemy, 0x38u);
            if (sor1_go_to_place(enemy)) return true;
            (void)sor1_enemy_walk(enemy);
            return false;
        }
        (void)once(enemy, 2u);
        (void)sor1_animation_face(enemy, 0x14u);
    }
    if (sor1_r8(enemy + 0x0Au) != 4u) return false;
    if (!flag(enemy, 4u)) return true;
    (void)sor1_animation_face(enemy, 0u);
    flag_clear(enemy, 2u);
    return counted(enemy + 0x50u);
}

/* State 8: it kicks, for as many frames as +$51 has. */
static void kicks(uint32_t enemy) {
    if (once(enemy, 1u)) {
        if (sor1_off_screen(enemy)) return;
        frames_go(enemy, true);
        (void)sor1_animation_face(enemy, 0u);
        if (flag(enemy, 4u)) {
            sor1_w16(enemy + 0x0Cu, 0x0303u);
            sor1_w8(enemy + 0x50u, 3u);
            sor1_w8(enemy + 0x51u, 0x50u);
        }
    }
    const int8_t hit = hit_by(enemy);
    if (hit < 0) return;
    if (hit > 0) sor1_w8(other_of(enemy) + 0x7Du, 1u);
    if (!counted(enemy + 0x51u) && (is_down(sor1_r8(target_of(enemy) + 0x30u)) || !kick(enemy))) return;
    state(enemy, (sor1_r8(enemy + 0x40u) & 2u) != 0u ? 0x0700u : 0x0100u);
}

/* @routine $00F038
 * An enemy of type $26, by its state (+$30). */
void sor1_enemy_type_26(uint32_t enemy) {
    switch (sor1_r8(enemy + 0x30u)) {
    case 0: starts(enemy, 1u); return;
    case 1: chooses(enemy, 0x00F0F6u); return;
    case 2:
        if ((sor1_r8(enemy + 0x40u) & 0x10u) != 0u) {
            sor1_w8(enemy + 0x30u, 0x0Cu);
            kneels(enemy);
        } else {
            sor1_w8(enemy + 0x30u, 0x0Bu);
        }
        return;
    case 3: sor1_enemy_down(enemy); return;
    case 4: sor1_enemy_waits(enemy); return;
    case 5: sor1_enemy_held(enemy); return;
    case 6: sor1_enemy_out(enemy); return;
    case 7: sor1_enemy_around(enemy); return;
    case 8: kicks(enemy); return;
    case 9: kicker_comes(enemy); return;
    case 10: sor1_enemy_hidden(enemy); return;
    case 11: sor1_enemy_struck(enemy); return;
    case 12: kneels(enemy); return;
    default: sor1_outside_slice(0x010362u); return;
    }
}
