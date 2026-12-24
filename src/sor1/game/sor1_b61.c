/* Batch 61: the weapons on the street and in a hand (+$52 is the one that holds them), the
 * pick-ups, and what the containers share: how they are touched, and their end. */
#include "sor1_game.h"

enum { OBJECT_BITS = 1, STATE = 0x30, HOLDER = 0x52 };

static void bits_set(uint32_t object, uint8_t bits) {
    sor1_w8(object + OBJECT_BITS, sor1_r8(object + OBJECT_BITS) | bits);
}
static void bits_clear(uint32_t object, uint8_t bits) {
    sor1_w8(object + OBJECT_BITS, (uint8_t)(sor1_r8(object + OBJECT_BITS) & ~(uint32_t)bits));
}
static void add16(uint32_t at, uint16_t add) { sor1_w16(at, (uint16_t)(sor1_r16(at) + add)); }
static void add8(uint32_t at, uint8_t add) { sor1_w8(at, (uint8_t)(sor1_r8(at) + add)); }
static uint32_t holder_of(uint32_t object) { return sor1_r16(object + HOLDER); }
static bool is_player(uint32_t object) { return sor1_r8(object) == 1u; }
static uint16_t signed_byte(uint8_t v) { return (uint16_t)(int16_t)(int8_t)v; }

/* Bit 0 of +1 of an object: hidden. */
enum { HIDDEN = 1 };

/* @routine $006ABC
 * Show an object: bit 6 of +1, and the first of its animations with tile 0. */
void sor1_state_next_shown(uint32_t object, uint32_t animations) {
    bits_set(object, 0x40u);
    sor1_state_next_0(object, animations, 0u);
}

static void cells_6d7(uint32_t row) {
    sor1_fill36(row, 0x06D706D7u);
    sor1_fill36(row + 0x50u, 0x06D706D7u);
}

/* @routine $005620
 * Fill 18 cells of two rows of the panel's map with cell $6D7, player 1's side. */
void sor1_panel_cells_off_1(void) { cells_6d7(0xFF600Au); }

/* @routine $00563E
 * Player 2's side. */
void sor1_panel_cells_off_2(void) { cells_6d7(0xFF6032u); }

/* Start a weapon: `damage` in +$34. */
static void weapon_start(uint32_t object, uint8_t damage, uint32_t animations) {
    sor1_stage_flags(object);
    bits_set(object, 0x40u);
    sor1_w8(object + 0x34u, damage);
    sor1_state_next_0(object, animations, 0u);
}

/* @routine $005C46
 * Start a weapon that leaves the list at $FFFB24: 5 in +$34, animations at $06FA06. */
void sor1_weapon_start_5c46(uint32_t object) {
    sor1_list_leave(object);
    weapon_start(object, 5u, 0x06FA06u);
}

/* @routine $006132
 * 3 in +$34, animations at $06FC1A. */
void sor1_weapon_start_6132(uint32_t object) { weapon_start(object, 3u, 0x06FC1Au); }

/* @routine $00620A
 * 4 in +$34, animations at $06FA9A. */
void sor1_weapon_start_620a(uint32_t object) { weapon_start(object, 4u, 0x06FA9Au); }

/* @routine $00623A
 * 4 in +$34, animations at $06FB5A. */
void sor1_weapon_start_623a(uint32_t object) { weapon_start(object, 4u, 0x06FB5Au); }

/* @routine $006270
 * 2 in +$34, animations at $06FD42. With an animation (+8) set already it is one made in
 * the game: 3 in +$50, and state 7 for animation 4, else state 8, on the list at $FFFB24. */
void sor1_weapon_start_6270(uint32_t object) {
    const uint16_t offset = sor1_r16(object + 8u);
    if (offset == 0u) {
        weapon_start(object, 2u, 0x06FD42u);
        return;
    }
    sor1_stage_flags(object);
    bits_set(object, 0x40u);
    sor1_w8(object + 0x34u, 2u);
    sor1_w8(object + 0x50u, 3u);
    if (offset != 4u) bits_set(object, 4u);
    sor1_w8(object + STATE, offset == 4u ? 7u : 8u);
    sor1_animation_set(object, 0x06FD42u, offset, 0u);
    if (offset != 4u) sor1_list_join(object);
}

/* @routine $0061CA
 * Start a broken piece ($0061E0 lets it fall): the third of the animations at $06FD42. */
void sor1_piece_start(uint32_t object) {
    sor1_stage_flags(object);
    bits_set(object, 0x40u);
    sor1_state_next_4(object, 0x06FD42u, 0u);
}

/* @routine $0061E0
 * An object that falls until it is over ground at its height, then ends. */
void sor1_piece_fall(uint32_t object) {
    uint16_t height;
    sor1_w32(object + 0x24u, sor1_r32(object + 0x24u) + 0x8800u);
    sor1_move(object);
    if (sor1_ground_here(object, &height) != 0u) sor1_object_end(object);
}

/* @routine $005BE2
 * Clear the 128 bytes of an object. */
void sor1_object_clear_5be2(uint32_t object) { (void)sor1_fill128(object, 0u); }

/* @routine $005D7C
 * End a weapon: off the list at $FFFB24, and cleared. */
void sor1_weapon_end(uint32_t object) {
    sor1_list_leave(object);
    sor1_object_end(object);
}

/* @routine $005DE0
 * Count +$56 down; at 0 the object ends. */
void sor1_count_end(uint32_t object) {
    add8(object + 0x56u, 0xFFu);
    if (sor1_r8(object + 0x56u) == 0u) sor1_object_end(object);
}

/* @routine $006368
 * The same code again. */
void sor1_count_end_6368(uint32_t object) { sor1_count_end(object); }

/* @routine $0063E4
 * When its animation is at frame 4 (+$A), the object ends (sor1_weapon_end()). */
void sor1_frame_4_end(uint32_t object) {
    if (sor1_r8(object + 0x0Au) == 4u) sor1_weapon_end(object);
}

/* The place of a held weapon in a player's hand, by the player's animation (+8, from $28: seven
 * words at $005FC8, each to a list by the player's character, +$50) and frame: X and height from the player, the
 * weapon's animation in +9 (bit 1 turned round with the player), bit 7 of the player's +1, and whether
 * it is swung (the list at $FFFB24 and hits). */
static void weapon_in_hand(uint32_t object, uint32_t player) {
    if ((object & 0xFFFFu) != sor1_r16(player + 0x5Eu)) {
        sor1_weapon_end(object);
        return;
    }
    const uint16_t animation = (uint16_t)(sor1_r16(player + 8u) - 0x28u);
    if (animation >= 0x1Cu) {
        bits_set(object, HIDDEN);
        sor1_list_leave(object);
        return;
    }
    bits_clear(object, HIDDEN);
    uint32_t at = 0x005FC8u;
    at += sor1_be16(sor1_data(at + ((animation >> 1) & 0xFEu), 2u));
    at += sor1_data(at + sor1_r8(player + 0x50u), 1u)[0];
    const uint8_t *place = sor1_data(at + sor1_r8(player + 0x0Au) * 3u, 3u);
    uint16_t x = signed_byte(place[0]);
    uint8_t face = sor1_r8(object) == 0x0Cu ? 0u : place[2] & 0x7Eu;
    if ((sor1_r8(player + 9u) & 2u) != 0u) {
        x = (uint16_t)-x;
        face ^= 2u;
    }
    sor1_w16(object + 0x10u, (uint16_t)(x + sor1_r16(player + 0x10u)));
    sor1_w8(object + 9u, face);
    sor1_w16(object + 0x18u, (uint16_t)(signed_byte(place[1]) + sor1_r16(player + 0x18u)));
    sor1_w16(object + 0x14u, sor1_r16(player + 0x14u));
    if ((place[2] & 0x80u) != 0u) bits_set(player, 0x80u);
    if ((place[2] & 1u) == 0u) {
        sor1_list_leave(object);
        return;
    }
    const uint8_t touch = sor1_touch(object);
    if (touch != 0u) {
        const uint32_t other = sor1_r16(object + 0x3Eu);
        sor1_w8(object + 0x7Cu, touch);
        if (is_player(other)) sor1_w8(other + 0x7Du, 1u);
    }
    sor1_list_join(object);
}

/* The same for one that is not a player, by its animation (+8, from $1C) and frame, from
 * the table at $0060A0. */
static void weapon_in_other_hand(uint32_t object, uint32_t by) {
    sor1_w16(object + 0x10u, sor1_r16(by + 0x10u));
    sor1_w16(object + 0x18u, sor1_r16(by + 0x18u));
    sor1_w16(object + 0x14u, sor1_r16(by + 0x14u));
    const uint16_t animation = sor1_r16(by + 8u), from = (uint16_t)((animation & 0xFFFDu) - 0x1Cu);
    if ((from & 0x8000u) != 0u) {
        bits_set(object, HIDDEN);
        return;
    }
    bits_clear(object, HIDDEN);
    uint32_t at = 0x0060A0u;
    at += (uint32_t)(int32_t)(int16_t)sor1_be16(sor1_data(at + (from >> 1), 2u));
    const uint8_t *place = sor1_data(at + sor1_r8(by + 0x0Au) * 3u, 3u);
    uint16_t x = signed_byte(place[0]);
    uint8_t face = place[2];
    if ((animation & 2u) != 0u) {
        x = (uint16_t)-x;
        face ^= 2u;
    }
    add16(object + 0x10u, x);
    add16(object + 0x18u, signed_byte(place[1]));
    add16(object + 0x14u, (face & 1u) != 0u ? 1u : 0xFFFFu);
    sor1_w8(object + 9u, face & 0xFEu);
}

/* @routine $005DDE
 * A weapon with a holder, by +$51: 0, it lies at the holder's height (state 1, off the
 * list at $FFFB24); 2, it shows and falls (state 2); else it goes with the holder's hand. */
void sor1_weapon_held(uint32_t object) {
    const uint8_t how = sor1_r8(object + 0x51u);
    const uint32_t holder = holder_of(object);
    if (how == 0u) {
        sor1_w8(object + STATE, 1u);
        sor1_w16(object + 0x18u, sor1_r16(holder + 0x18u));
        sor1_list_leave(object);
    } else if (how == 2u) {
        bits_clear(object, HIDDEN);
        sor1_w8(object + 0x51u, 0u);
        sor1_w8(object + STATE, 2u);
        sor1_w16(object + 0x24u, 2u);
        sor1_list_leave(object);
    } else if (is_player(holder)) {
        weapon_in_hand(object, holder);
    } else {
        weapon_in_other_hand(object, holder);
    }
}

/* @routine $005C66
 * A weapon on the ground. Taken three times (+$50), it blinks for 16 frames and ends (state
 * 5). Taken (1 in +$51), it goes to the hand (state 4). Else the ground may move it, and in
 * stage 7 it is put at height $88 on ground at height 0 or $60. */
void sor1_weapon_lies(uint32_t object) {
    if (sor1_r8(object + 0x50u) >= 3u) {
        bits_set(object, 4u);
        sor1_w8(object + 0x56u, 0x10u);
        sor1_w8(object + STATE, 5u);
        sor1_animation_start(object, sor1_r32(object + 4u), 0x14u);
        return;
    }
    if (sor1_r8(object + 0x51u) == 1u) {
        add8(object + 0x50u, 1u);
        sor1_w8(object + STATE, 4u);
        sor1_weapon_held(object);
        return;
    }
    sor1_w8(object + 0x51u, 0u);
    uint16_t height;
    const uint8_t kind = sor1_ground_here(object, &height);
    if (kind == 2u) add16(object + 0x10u, 1u);
    if (kind == 3u) add16(object + 0x10u, 0xFFFFu);
    if (kind == 1u && sor1_r16(0xFFFF02u) == 6u && (height == 0u || height == 0x60u)) sor1_w16(object + 0x18u, 0x88u);
}

/* @routine $005D34
 * A thrown weapon: off the screen it ends. A touch or +$7C ends its flight (state 7); over
 * the ground (state 6) it goes back at a quarter of its speed. */
void sor1_weapon_flies(uint32_t object) {
    if (!sor1_near_screen(object)) {
        sor1_weapon_end(object);
        return;
    }
    const bool touched = sor1_touch(object) != 0u;
    if (touched) {
        const uint32_t other = sor1_r16(object + 0x3Eu);
        if (is_player(other)) sor1_w8(other + 0x7Du, 1u);
    }
    if (touched || sor1_r8(object + 0x7Cu) != 0u) {
        sor1_w8(object + STATE, 7u);
        sor1_list_leave(object);
        return;
    }
    uint16_t height;
    if (sor1_ground_here(object, &height) == 0u) {
        sor1_move(object);
        return;
    }
    sor1_w8(object + STATE, 6u);
    sor1_w32(object + 0x1Cu, (uint32_t)((int32_t)(0u - sor1_r32(object + 0x1Cu)) >> 2));
    sor1_list_leave(object);
}

/* @routine $005D84
 * A held weapon that is thrown (3 in +$51): it leaves 48 pixels ahead, 16 lower, at 16
 * pixels a frame, to the left with animation 6, else to the right with 4 (state 3). Bit 1 of +9 means left, but
 * right for a player's, which also goes on the list at $FFFB24. */
void sor1_weapon_throw(uint32_t object) {
    if (sor1_r8(object + 0x51u) != 3u) {
        sor1_weapon_held(object);
        return;
    }
    const uint32_t holder = holder_of(object);
    const bool left = ((sor1_r8(object + 9u) & 2u) != 0u) != is_player(holder);
    add16(object + 0x10u, left ? 0xFFD0u : 0x30u);
    add16(object + 0x18u, 0x10u);
    sor1_w16(object + 0x1Cu, left ? 0xFFF0u : 0x10u);
    sor1_w8(object + STATE, 3u);
    sor1_w16(object + 8u, left ? 6u : 4u);
    sor1_w8(object + 0x51u, 0u);
    if (is_player(holder)) sor1_list_join(object);
}

/* @routine $00614E
 * A held weapon that breaks the first time +$7C is set: sound $C0, the animations at
 * $06FCAE, and three pieces of type $1E, their speeds from $0061B2 (up) and $0061B8 (X,
 * turned round unless bit 1 of +9 is set). Then as sor1_weapon_held().
 * @inside $0061AA the end of the pieces' loop */
void sor1_weapon_held_breaks(uint32_t object) {
    if (sor1_r8(object + 0x7Cu) != 0u && sor1_r8(object + 0x54u) == 0u) {
        sor1_w8(object + 0x54u, 1u);
        sor1_w32(object + 4u, 0x0006FCAEu);
        sor1_sound_queue(0xC0u);
        uint32_t made;
        for (uint32_t i = 0; i < 6u && sor1_free_cd00(&made); i += 2u) {
            sor1_w8(made, 0x1Eu);
            sor1_place_copy(object, made);
            const uint8_t *speeds = sor1_data(0x0061B2u + i, 8u);
            const uint16_t x = sor1_be16(speeds + 6);
            sor1_w16(made + 0x24u, sor1_be16(speeds));
            sor1_w16(made + 0x1Cu, (sor1_r8(object + 9u) & 2u) != 0u ? x : (uint16_t)-x);
        }
    }
    sor1_weapon_held(object);
}

/* @routine $0062DA
 * A held weapon that is thrown (3 in +$51) in an arc: 48 pixels ahead, 16 lower, at 6
 * pixels a frame and 3 up (state 2), on the list at $FFFB24. */
void sor1_weapon_lob(uint32_t object) {
    if (sor1_r8(object + 0x51u) != 3u) {
        sor1_weapon_held(object);
        return;
    }
    const bool left = (sor1_r8(object + 9u) & 2u) != 0u;
    add16(object + 0x10u, left ? 0xFFD0u : 0x30u);
    add16(object + 0x18u, 0x10u);
    sor1_w16(object + 0x1Cu, left ? 0xFFFAu : 6u);
    sor1_w16(object + 0x24u, 0xFFFDu);
    sor1_w8(object + STATE, 2u);
    sor1_list_join(object);
}

/* @routine $0062BA
 * That weapon in the air (state 3): off the screen it ends; a touch, +$7C or the ground breaks
 * it, as sor1_fall_break() does (the original joins it at $006328). No route runs this. */
void sor1_weapon_lobbed(uint32_t object) {
    if (!sor1_near_screen(object)) {
        sor1_weapon_end(object);
        return;
    }
    uint16_t height;
    if (sor1_touch(object) == 0u && sor1_r8(object + 0x7Cu) == 0u && sor1_ground_here(object, &height) == 0u) {
        sor1_move(object);
        return;
    }
    uint32_t made;
    bits_set(object, HIDDEN);
    sor1_w8(object + STATE, 6u);
    sor1_w8(object + 0x56u, 1u);
    if (sor1_free_c900(&made)) {
        sor1_w8(made, 0x0Cu);
        sor1_place_copy(object, made);
        sor1_w16(made + 8u, 4u);
        sor1_w8(made + 0x56u, 4u);
    }
    sor1_list_leave(object);
}

/* @routine $006372
 * Every second frame, an object of type $0C with animation 6 near this one, by its count
 * (+$58) and the table at $0063C4. After the eighth this one ends. */
void sor1_bursts_make(uint32_t object) {
    add8(object + 0x56u, 0xFFu);
    if (sor1_r8(object + 0x56u) != 0u) return;
    sor1_w8(object + 0x56u, 2u);
    const uint16_t count = sor1_r16(object + 0x58u);
    uint32_t made;
    if (!sor1_free_d080(&made)) return;
    const uint8_t *from = sor1_data(0x0063C4u + (uint32_t)(int32_t)(int16_t)(uint16_t)(count * 4u), 4u);
    sor1_w8(made, 0x0Cu);
    sor1_w16(made + 0x14u, sor1_r16(object + 0x14u));
    sor1_w16(made + 0x10u, (uint16_t)(sor1_r16(object + 0x10u) + sor1_be16(from)));
    sor1_w16(made + 0x18u, (uint16_t)(sor1_r16(object + 0x18u) + sor1_be16(from + 2)));
    sor1_w16(made + 8u, 6u);
    if (count >= 7u) {
        sor1_object_end(object);
    } else {
        sor1_w16(object + 0x58u, (uint16_t)(count + 1u));
    }
}

/* Start a pick-up of `kind` (+$50; sor1_pickup_give()). */
static void pickup_start(uint32_t object, uint8_t kind, uint32_t animations) {
    sor1_w8(object + 0x50u, kind);
    sor1_stage_flags(object);
    sor1_state_next_shown(object, animations);
    sor1_list_leave(object);
}

/* @routine $00699E
 * Start a pick-up: a player's whole strength. */
void sor1_pickup_start_strength(uint32_t object) { pickup_start(object, 0u, 0x06F2B0u); }
/* @routine $00693C
 * A quarter of it. */
void sor1_pickup_start_quarter(uint32_t object) { pickup_start(object, 1u, 0x06F2C0u); }
/* @routine $00695E
 * A life. */
void sor1_pickup_start_life(uint32_t object) { pickup_start(object, 2u, 0x06F2D0u); }
/* @routine $00697E
 * A special attack. */
void sor1_pickup_start_special(uint32_t object) { pickup_start(object, 3u, 0x06F2E0u); }
/* @routine $0068F8
 * Score, entry $0E. */
void sor1_pickup_start_score(uint32_t object) { pickup_start(object, 4u, 0x07222Cu); }
/* @routine $00691A
 * Score, entry $0A. */
void sor1_pickup_start_score_2(uint32_t object) { pickup_start(object, 5u, 0x07223Cu); }

/* @routine $0069CC
 * A pick-up that the player at +$52 has taken (+$51) gives what it holds and ends. */
void sor1_pickup_taken(uint32_t object) {
    if (sor1_r8(object + 0x51u) == 0u) return;
    sor1_pickup_give(object, holder_of(object));
    sor1_object_end(object);
}

/* @routine $006AD0
 * sor1_touch(), with the way the thing hit goes in `*side`: 2 to the right, 0 to the left, by
 * the object's own X speed, or, when it is still, the way the other (+$3E) looks.
 * Not set when nothing touches it. */
uint8_t sor1_touch_side(uint32_t object, uint16_t *side) {
    const uint8_t touch = sor1_touch(object);
    if (touch == 0u) return 0u;
    const int32_t speed = (int32_t)sor1_r32(object + 0x1Cu);
    const bool left = speed != 0 ? speed < 0 : (sor1_r8(sor1_r16(object + 0x3Eu) + 9u) & 2u) != 0u;
    *side = left ? 0u : 2u;
    return touch;
}

/* @routine $006C6E
 * End a container: cleared, and a type $45 leaves the list at $FFFB24 first. */
void sor1_container_end(uint32_t object) {
    if (sor1_r8(object) == 0x45u) sor1_list_leave(object);
    (void)sor1_fill128(object, 0u);
}

/* @inside $006A70
 * End an object once the camera is $60 pixels past it, or, in stage 8, more than $168 before it. */
void sor1_passed_end(uint32_t object) {
    const uint16_t camera = sor1_r16(0xFFE002u), x = sor1_r16(object + 0x10u);
    if (sor1_r16(0xFFFF02u) == 7u ? (uint16_t)(camera + 0x168u) >= x : (uint16_t)(camera - 0x60u) < x) return;
    sor1_container_end(object);
}

/* @routine $006A66
 * The same, unless it is taken (1 in +$51). */
void sor1_untaken_end(uint32_t object) {
    if (sor1_r8(object + 0x51u) != 1u) sor1_passed_end(object);
}
