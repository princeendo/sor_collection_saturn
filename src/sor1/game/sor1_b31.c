/* Batch 31: a player hit, thrown, held and holding. */
#include "sor1_game.h"

static bool counted(uint32_t player, uint32_t counter) {
    const uint8_t left = (uint8_t)(sor1_r8(player + counter) - 1u);
    sor1_w8(player + counter, left);
    return left == 0u;
}

static bool faces_left(uint32_t player) { return (sor1_r8(player + 0x30u) & 1u) != 0u; }
static void add16(uint32_t at, uint16_t value) { sor1_w16(at, (uint16_t)(sor1_r16(at) + value)); }
static void set_bits(uint32_t at, uint8_t bits) { sor1_w8(at, sor1_r8(at) | bits); }

/* Turn a player to the object at `other`. */
static void turn_to(uint32_t player, uint32_t other) {
    const bool right_of = sor1_r16(player + 0x10u) >= sor1_r16(other + 0x10u);
    sor1_w8(player + 0x30u, (uint8_t)((sor1_r8(player + 0x30u) & 0xFEu) | (right_of ? 1u : 0u)));
}

/* @inside $0033E4
 * A player with no strength left, unless its state is 0: a cry, no weapon, nobody held
 * (its own +$37 gets bit 1 for a player, bit 2 for another), thrown up away from the
 * object at +$7E in state $56, and a life less. */
void sor1_player_beaten(uint32_t player) {
    if (sor1_r8(player + 0x30u) == 0u) return;
    sor1_player_cry_2(player);
    sor1_let_go(player);
    set_bits(player + 0x59u, 2u);
    const uint32_t held = sor1_r16(player + 0x4Cu), by = sor1_r16(player + 0x7Eu);
    if (held != 0u) {
        set_bits(player + 0x37u, sor1_r8(held) == 1u ? 2u : 4u);
        sor1_w16(player + 0x4Cu, 0u);
    }
    if (by != 0u) sor1_w8(player + 0x30u, sor1_r16(by + 0x10u) < sor1_r16(player + 0x10u) ? 1u : 0u);
    sor1_w8(player + 0x40u, 0u);
    sor1_state_kept(player, 0x56u);
    sor1_w32(player + 0x24u, 0xFFF70000u);
    sor1_life_take(player);
}

/* @inside $003496
 * A blow that knocks a player down: sound $A2, $A4 from type $26; it turns to the one that
 * hit it and flies, or is beaten. */
static void knocked(uint32_t player) {
    const uint32_t by = sor1_r16(player + 0x7Eu);
    sor1_sound_queue(sor1_r8(by) == 0x26u ? 0xA4u : 0xA2u);
    turn_to(player, by);
    if (sor1_player_hit(player)) sor1_player_beaten(player);
    else sor1_knocked_up(player);
}

/* @inside $0034E6
 * @inside $0034EA
 * A player is held by the object at +$7E (then at +$4C too): state $78, or $7A. */
static void seized(uint32_t player, uint8_t state) {
    sor1_let_go(player);
    sor1_state_kept(player, state);
    sor1_clear_4c(player);
    sor1_w16(player + 0x4Cu, sor1_r16(player + 0x7Eu));
    sor1_w32(player + 0x24u, 0u);
}

/* @routine $00333E
 * What a hit (+$7C is 1) does to a player, by its kind (+$7D): 0 a blow, or a fall in the
 * air; 1 a fall; 2 and 3 a hold; the others nothing. Nothing either while bit 1 of +$59 is
 * set, as it is in states $50 to $5F. With no strength left it is beaten. One that holds
 * another lets it go: a player's +$7D becomes 5, and in states $78 to $7D any other holder's
 * +$37 gets bit 2; else the player's own +$7D becomes 5. */
void sor1_player_struck(uint32_t player) {
    if ((sor1_r8(player + 0x59u) & 2u) != 0u) return;
    const uint8_t state = sor1_r8(player + 0x30u), kind = sor1_r8(player + 0x7Du);
    if (state >= 0x50u && state < 0x60u) {
        set_bits(player + 0x59u, 2u);
        return;
    }
    if ((int16_t)sor1_r16(player + 0x32u) <= 0) {
        sor1_player_beaten(player);
        return;
    }
    if (sor1_r8(player + 0x7Cu) != 1u) return;
    sor1_w8(player + 0x37u, 0u);
    const uint32_t held = sor1_r16(player + 0x4Cu);
    if (held != 0u) {
        if (sor1_r8(held) == 1u) {
            sor1_w8(held + 0x7Du, 5u);
            set_bits(player + 0x37u, 2u);
        } else if (state >= 0x78u && state < 0x7Eu) {
            set_bits(held + 0x37u, 4u);
        } else {
            sor1_w8(player + 0x7Du, 5u);
        }
    }
    switch (kind) {
    case 0u:
        if (sor1_r32(player + 0x24u) != 0u) {
            knocked(player);
            return;
        }
        if (sor1_player_hit(player)) {
            sor1_player_beaten(player);
            return;
        }
        sor1_sound_queue(0xA2u);
        sor1_let_go(player);
        set_bits(player + 0x59u, 2u);
        sor1_state_toward(player, 0x5Au);
        sor1_w8(player + 0x41u, 0x0Au);
        sor1_clear_4c(player);
        return;
    case 1u: knocked(player); return;
    case 2u: seized(player, 0x78u); return;
    case 3u: seized(player, 0x7Au); return;
    default: return;
    }
}

/* @inside $00235A
 * After 4 frames of the hold with the pad to the player's back, in a row or not (+$63), it lets go and turns round;
 * another player's +$7D becomes 5. */
static void hold_turn(uint32_t player) {
    const uint8_t pad = sor1_r8(player + 0x54u);
    if ((pad & 0x0Cu) == 0u) return;
    const bool left = (sor1_r16(player + 8u) & 2u) != 0u;
    if (((pad & 4u) != 0u) == left) return;
    const uint8_t time = (uint8_t)(sor1_r8(player + 0x63u) - 1u);
    sor1_w8(player + 0x63u, time);
    if ((time & 0x80u) == 0u) return;
    const uint32_t other = sor1_r16(player + 0x4Cu);
    if (sor1_r8(other) == 1u) sor1_w8(other + 0x7Du, 5u);
    sor1_w8(player + 0x7Du, 0u);
    sor1_w16(player + 0x4Cu, 0u);
    sor1_w8(player + 0x30u, sor1_r8(player + 0x30u) ^ 1u);
    sor1_stand(player);
}

/* @routine $0022E0
 * A player's state while it holds another from behind: the hold can end, bit 3 of +$37
 * brings state $82 (and 16 pixels down), and a player held in state $7C cannot be moved;
 * else the buttons vault or throw, and the pad lets go. */
void sor1_state_hold_behind(uint32_t player) {
    if (sor1_hold_lost(player)) return;
    sor1_w32(player + 0x24u, 0u);
    if (sor1_hold_broken(player)) return;
    const uint8_t flags = sor1_r8(player + 0x37u);
    sor1_w8(player + 0x37u, flags & 0xF7u);
    if ((flags & 8u) != 0u) {
        sor1_w8(player + 0x4Eu, 5u);
        add16(player + 0x18u, 0x10u);
        sor1_state_kept(player, 0x82u);
        return;
    }
    const uint32_t other = sor1_r16(player + 0x4Cu);
    if (sor1_r8(other) == 1u && (sor1_r8(other + 0x30u) & 0xFEu) == 0x7Cu) return;
    if (!sor1_hold_vault(player) && !sor1_hold_throw(player)) hold_turn(player);
}

/* @routine $002260
 * The same from the front: the buttons vault or strike. A vault over a player with $FFFA43
 * clear is state $90 at once, with bit 6 of +$59 and 5 in +$4E. */
void sor1_state_hold_front(uint32_t player) {
    if (sor1_hold_lost(player)) return;
    sor1_w32(player + 0x24u, 0u);
    if (sor1_hold_broken(player)) return;
    if (sor1_hold_vault(player)) {
        if (sor1_r8(0xFFFA43u) != 0u || sor1_r8(sor1_r16(player + 0x4Cu)) != 1u) return;
        set_bits(player + 0x59u, 0x40u);
        sor1_w8(player + 0x4Eu, 5u);
        sor1_state_side(player, 0x90u);
    } else if (!sor1_hold_blow(player)) {
        hold_turn(player);
    }
}

/* The end of a throw: 32 pixels forward and up into the air, with an X speed against that of
 * state $5C, which is backward. */
static void thrown_off(uint32_t player) {
    add16(player + 0x10u, faces_left(player) ? 0xFFE0u : 0x20u);
    sor1_knocked_up(player);
    sor1_w16(player + 0x24u, 0xFFFDu);
    sor1_w32(player + 0x1Cu, (sor1_r16(player + 0x1Cu) & 0x8000u) != 0u ? 0x00038000u : 0xFFFC8000u);
    sor1_w8(player + 0x45u, 1u);
}

static void next_frame(uint32_t player) {
    sor1_w8(player + 0x0Au, (uint8_t)(sor1_r8(player + 0x0Au) + 1u));
    sor1_w8(player + 0x51u, 1u);
}

/* @routine $00284A
 * A thrown player's state: a frame every 3 (+$4E), then off after frame 2. */
void sor1_state_thrown(uint32_t player) {
    sor1_take_34(player);
    if (!counted(player, 0x4Eu)) return;
    if (sor1_r8(player + 0x0Au) == 2u) {
        thrown_off(player);
        return;
    }
    sor1_w8(player + 0x4Eu, 3u);
    next_frame(player);
}

/* @routine $0028A2
 * Another: first 30 pixels forward and 8 down (once, bit 1 of +$40), and off after frame 1. */
void sor1_state_thrown_2(uint32_t player) {
    sor1_take_34(player);
    if (!counted(player, 0x4Eu)) return;
    const uint8_t frame = sor1_r8(player + 0x0Au), flags = sor1_r8(player + 0x40u);
    if (frame == 1u) {
        thrown_off(player);
        return;
    }
    if (frame == 0u) sor1_w8(player + 0x40u, flags | 2u);
    if (frame == 0u && (flags & 2u) == 0u) {
        add16(player + 0x10u, faces_left(player) ? 0xFFE2u : 0x1Eu);
        add16(player + 0x18u, 8u);
    } else {
        next_frame(player);
    }
    sor1_w8(player + 0x4Eu, 3u);
}

/* @routine $002AA4
 * A held player's state: let go (+$7D is 5) it stands; with bit 0 of +$44, cleared, it is
 * thrown the way it faces (bit 1 of +9). */
void sor1_state_held(uint32_t player) {
    sor1_take_34(player);
    if (sor1_r8(player + 0x7Du) == 5u) {
        sor1_state_kept(player, 2u);
        return;
    }
    const uint8_t flags = sor1_r8(player + 0x44u);
    sor1_w8(player + 0x44u, flags & 0xFEu);
    if ((flags & 1u) == 0u) return;
    sor1_knocked_up(player);
    sor1_w32(player + 0x1Cu, (sor1_r8(player + 9u) & 2u) != 0u ? 0xFFFC8000u : 0x00038000u);
    sor1_w8(player + 0x45u, 1u);
}

/* @routine $0026E2
 * The vault over a held one (states $76 and $80, and back). At frame 3, when something is
 * just ahead at a new frame or the ground 48 pixels on is at $60 or 0, it turns back: the
 * other of the two states. At frame 6 it holds the other side, $60 or $66 (a held player's
 * +$7D 2 or 3); the second time (bit 7 of +$4B) it lets go, turned, in state $14, or $40
 * with a weapon. */
void sor1_state_vault(uint32_t player) {
    sor1_frame_step(player);
    if (sor1_r8(player + 0x0Au) == 3u) {
        uint16_t height = 0u;
        if (sor1_r8(player + 0x51u) == 0u || !sor1_blocked_ahead(player)) {
            (void)sor1_ground_x(player, faces_left(player) ? 0xFFD0u : 0x30u, &height);
        }
        if (height == 0x60u || height == 0u) {
            const uint8_t state = sor1_r8(player + 0x30u) >= 0x78u ? 0x76u : 0x80u;
            sor1_state_set(player, (uint8_t)(state + (faces_left(player) ? 0u : 1u)));
            sor1_w8(player + 0x0Au, 3u);
        }
    }
    if (sor1_r8(player + 0x0Au) != 6u) return;
    const uint8_t flags = sor1_r8(player + 0x4Bu);
    const uint32_t other = sor1_r16(player + 0x4Cu);
    const bool is_player = sor1_r8(other) == 1u;
    sor1_w8(player + 0x4Bu, flags | 0x80u);
    if ((flags & 0x80u) == 0u) {
        const bool front = sor1_r8(player + 0x30u) >= 0x80u;
        if (is_player) sor1_w8(other + 0x7Du, front ? 2u : 3u);
        sor1_state_set(player, (uint8_t)((front ? 0x60u : 0x66u) + (faces_left(player) ? 0u : 1u)));
    } else {
        sor1_w8(player + 0x30u, sor1_r8(player + 0x30u) ^ 1u);
        if (sor1_r8(player + 0x60u) != 0u) sor1_state_go_side(player, 0x40u);
        else sor1_state_kept(player, 0x14u);
        if (is_player) {
            add16(player + 0x10u, faces_left(player) ? 0x10u : 0xFFF0u);
            sor1_w8(other + 0x7Du, 5u);
        } else {
            sor1_w8(player + 0x7Du, 0u);
        }
    }
    sor1_sound_queue(0xA1u);
}

static void freed(uint32_t player) {
    sor1_w16(player + 0x4Cu, 0u);
    sor1_state_kept(player, 2u);
}

/* After its frame time a held player is free: bit 1 of its +$37, or bit 2 of its holder's
 * when that is no player. */
static void slip(uint32_t player) {
    if (!counted(player, 0x0Du)) return;
    const uint32_t holder = sor1_r16(player + 0x4Cu);
    if (sor1_r8(holder) == 1u) set_bits(player + 0x37u, 2u);
    else set_bits(holder + 0x37u, 4u);
    freed(player);
}

/* @routine $0024C4
 * A player held from the front, by what its holder does (+$7D, 0 to 12): it slips away
 * after its frame time, is held from behind (3), let go (5), struck (8), thrown (6, 7, 9,
 * 11), or knocked down when the holder's frame hits (12; the original first turns it away
 * from the holder, which the knock undoes). */
void sor1_state_held_front(uint32_t player) {
    const uint32_t holder = sor1_r16(player + 0x4Cu);
    sor1_w32(player + 0x24u, 0u);
    switch (sor1_r8(player + 0x7Du)) {
    case 3u: seized(player, 0x7Au); return;
    case 5u: freed(player); return;
    case 6u:
        sor1_w8(player + 0x4Eu, 5u);
        sor1_state_kept(player, 0x82u);
        return;
    case 7u:
        sor1_w8(player + 0x59u, sor1_r8(player + 0x59u) & 0xBFu);
        sor1_w8(player + 0x4Eu, 5u);
        sor1_state_side(player, 0x90u);
        return;
    case 8u:
        if (sor1_player_hit(player)) {
            sor1_player_beaten(player);
            return;
        }
        sor1_sound_queue(0xA2u);
        sor1_w8(player + 0x41u, 8u);
        sor1_state_kept(player, 0x8Au);
        return;
    case 9u:
        sor1_w8(player + 0x4Eu, 5u);
        sor1_state_kept(player, 0x88u);
        return;
    case 11u: sor1_state_kept(player, 0x8Cu); return;
    case 12u:
        if (sor1_r8(holder + 0x0Au) != (sor1_r8(holder + 0x50u) == 2u ? 3u : 1u)) return;
        sor1_w16(player + 0x7Cu, 0x0101u);
        knocked(player);
        return;
    default: slip(player); return;
    }
}

/* @routine $0025B8
 * A player held from behind, by +$7D: held from the front (2), state $84 with its weapon
 * gone (4), let go (5) or thrown (11). Else button 4 while bit 7 of +$58 is set and +$62
 * counts down is state $7E (animation $80 or $82 for character 2) with bit 3 of the holder's +$37,
 * button 5 state $7C unless the holder is of type $58 or in state $76 or $80; and it
 * slips away after its frame time. */
void sor1_state_held_behind(uint32_t player) {
    const uint32_t holder = sor1_r16(player + 0x4Cu);
    sor1_w32(player + 0x24u, 0u);
    switch (sor1_r8(player + 0x7Du)) {
    case 2u: seized(player, 0x78u); return;
    case 4u:
        sor1_w8(player + 0x40u, 0u);
        sor1_w8(player + 0x41u, 2u);
        sor1_state_kept(player, 0x84u);
        sor1_let_go(player);
        return;
    case 5u: freed(player); return;
    case 11u: sor1_state_kept(player, 0x8Cu); return;
    default: break;
    }
    const uint8_t pressed = sor1_r8(player + 0x55u);
    if ((sor1_r8(player + 0x58u) & 0x80u) != 0u) {
        const bool late = counted(player, 0x62u);
        if (!late && (pressed & 0x10u) != 0u) {
            set_bits(holder + 0x37u, 8u);
            sor1_state_side(player, 0x7Eu);
            if (sor1_r8(player + 0x50u) == 2u) {
                sor1_w16(player + 8u, (uint16_t)((sor1_r16(player + 8u) & 2u) + 0x80u));
                sor1_w8(player + 0x0Cu, 0x0Fu);
                sor1_frame_time(player);
            }
        }
        if (late || (pressed & 0x10u) != 0u) sor1_w8(player + 0x58u, sor1_r8(player + 0x58u) & 0x7Fu);
    }
    const uint8_t state = sor1_r8(holder + 0x30u) & 0xFEu;
    if (sor1_r8(holder) != 0x58u && state != 0x76u && state != 0x80u && (pressed & 0x20u) != 0u) {
        sor1_sound_queue(0xA0u);
        sor1_state_side(player, 0x7Cu);
        return;
    }
    slip(player);
}

/* @routine $00291E
 * A player thrown from behind: every 4 frames (+$41) the next of five steps (+$40), each
 * with its offsets; at the last it lands hard ($004D40), takes +$56 from its strength and
 * bounces in state $72, or is beaten. */
void sor1_state_slammed(uint32_t player) {
    sor1_take_34(player);
    if (!counted(player, 0x41u)) return;
    const uint8_t step = (uint8_t)(sor1_r8(player + 0x40u) + 1u);
    const bool left = faces_left(player);
    sor1_w8(player + 0x40u, step);
    sor1_w8(player + 0x41u, 4u);
    switch (step) {
    case 1u:
        if (sor1_r8(sor1_r16(player + 0x4Cu)) != 1u) {
            add16(player + 0x10u, (sor1_r8(player + 9u) & 2u) != 0u ? 0x10u : 0xFFF0u);
        }
        add16(player + 0x18u, 0xFFF8u);
        return;
    case 2u:
        sor1_w16(player + 8u, (uint16_t)((sor1_r16(player + 8u) & 2u) + 0x90u));
        sor1_w8(player + 0x51u, 1u);
        sor1_w16(player + 0x4Cu, 0u);
        sor1_state_speed(player);
        add16(player + 0x18u, 0xFFD8u);
        return;
    case 3u:
        add16(player + 0x10u, left ? 0x10u : 0xFFF0u);
        add16(player + 0x18u, 0x10u);
        return;
    case 4u:
        add16(player + 0x10u, left ? 0x20u : 0xFFE0u);
        add16(player + 0x18u, 0x20u);
        sor1_w8(player + 0x0Au, 1u);
        sor1_w8(player + 0x51u, 1u);
        return;
    case 5u: {
        add16(player + 0x1Cu, left ? 2u : 0xFFFEu);
        sor1_w8(player + 0x40u, 0u);
        sor1_w32(player + 0x24u, 0xFFFC0000u);
        sor1_w8(player + 0x30u, left ? 0x73u : 0x72u);
        sor1_shake_start();
        if (sor1_player_hurt(player, sor1_r8(player + 0x56u))) sor1_player_beaten(player);
        return;
    }
    default: return;
    }
}
