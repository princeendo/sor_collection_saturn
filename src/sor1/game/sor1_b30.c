/* Batch 30: how the players' states follow each other: standing, picking up, jumping,
 * holding and being held. */
#include "sor1_game.h"

/* Count a byte of a player down; true when it comes to 0. */
static bool counted(uint32_t player, uint32_t counter) {
    const uint8_t left = (uint8_t)(sor1_r8(player + counter) - 1u);
    sor1_w8(player + counter, left);
    return left == 0u;
}

static uint8_t faced(uint32_t player, uint8_t state) { return (uint8_t)(state + (sor1_r8(player + 0x30u) & 1u)); }
static uint8_t next(uint32_t player) { return (uint8_t)(sor1_r8(player + 0x30u) + 2u); }

/* @routine $002EE8
 * sor1_state_set_kept() of the state for the side the player faces: `state` (right) or
 * the one after it. */
void sor1_state_kept(uint32_t player, uint8_t state) { sor1_state_set_kept(player, faced(player, state)); }

/* @routine $002C74
 * The same with sor1_state_set(). */
void sor1_state_side(uint32_t player, uint8_t state) { sor1_state_set(player, faced(player, state)); }

/* @routine $002DE6
 * The same with sor1_state_go(). */
void sor1_state_go_side(uint32_t player, uint8_t state) { sor1_state_go(player, faced(player, state)); }

/* @routine $002ED0
 * sor1_state_set_kept() of the state for the side of the object at +$7E: one more when
 * that is not to the right. */
void sor1_state_toward(uint32_t player, uint8_t state) {
    const uint16_t other = sor1_r16(player + 0x7Eu);
    if (other != 0u && sor1_r16(player + 0x10u) >= sor1_r16(other + 0x10u)) state++;
    sor1_state_set_kept(player, state);
}

/* The standing state, with a weapon or without. */
void sor1_stand(uint32_t player) {
    if (sor1_r8(player + 0x60u) != 0u) sor1_state_go_side(player, 0x30u);
    else sor1_state_kept(player, 2u);
}

/* @routine $00351E
 * Take what the object at +$7E takes (+$34), or else +$56, from a player's strength; true
 * when none is left. */
bool sor1_player_hit(uint32_t player) {
    const uint8_t amount = sor1_r8(sor1_r16(player + 0x7Eu) + 0x34u);
    return sor1_player_hurt(player, amount != 0u ? amount : sor1_r8(player + 0x56u));
}

/* @routine $002A22
 * A player's state: every 4 frames (+$4E) the next frame; after frame 2 it lets go of the
 * object at +$4C (its +$7D is 5) and goes up, in the next state. */
void sor1_state_2a22(uint32_t player) {
    if (!counted(player, 0x4Eu)) return;
    sor1_w8(player + 0x4Eu, 4u);
    const uint8_t frame = sor1_r8(player + 0x0Au);
    if (frame != 2u) {
        sor1_w8(player + 0x0Au, (uint8_t)(frame + 1u));
        sor1_w8(player + 0x51u, 1u);
        return;
    }
    const uint32_t other = sor1_r16(player + 0x4Cu);
    sor1_w16(player + 0x4Cu, 0u);
    sor1_w8(other + 0x7Du, 5u);
    sor1_w16(player + 0x24u, 0xFFFDu);
    sor1_w16(player + 0x18u, (uint16_t)(sor1_r16(player + 0x18u) - 0x18u));
    sor1_w8(player + 0x41u, 2u);
    sor1_state_set(player, next(player));
}

/* @routine $002A6E
 * A player's state in the air under weak gravity: its animation runs +$41 times, then it is
 * 16 lower and in the next state. */
void sor1_state_2a6e(uint32_t player) {
    sor1_gravity_weak(player);
    const uint8_t before = sor1_r8(player + 0x0Au);
    sor1_frame_step(player);
    const uint8_t frame = sor1_r8(player + 0x0Au);
    if (frame == before || frame != 0u || !counted(player, 0x41u)) return;
    sor1_w16(player + 0x18u, (uint16_t)(sor1_r16(player + 0x18u) + 0x10u));
    sor1_state_set(player, next(player));
}

/* @inside $00384E
 * A jump's speed in X (3 pixels a frame), and the side, from left and right on the pad. */
static void jump_way(uint32_t player) {
    const uint8_t pad = sor1_r8(player + 0x54u), state = sor1_r8(player + 0x30u), side = sor1_r8(player + 9u);
    if ((pad & 4u) != 0u) {
        sor1_w8(player + 0x30u, state | 1u);
        sor1_w8(player + 9u, side | 2u);
        sor1_w32(player + 0x1Cu, 0xFFFD0000u);
    } else if ((pad & 8u) != 0u) {
        sor1_w8(player + 0x30u, state & 0xFEu);
        sor1_w8(player + 9u, side & 0xFDu);
        sor1_w32(player + 0x1Cu, 0x00030000u);
    }
}

/* @routine $002158
 * A player's state before a jump with a weapon: after its frame time, the jump. */
void sor1_state_jump_armed(uint32_t player) {
    if (!counted(player, 0x0Du)) return;
    sor1_state_go(player, next(player));
    sor1_jump_speed(player);
    jump_way(player);
}

/* @routine $001FC0
 * The same without one. */
void sor1_state_jump(uint32_t player) {
    if (!counted(player, 0x0Du)) return;
    sor1_state_set_kept(player, next(player));
    sor1_jump_speed(player);
    jump_way(player);
}

/* @routine $002100
 * Character 1's blow to the back (states $22 and $4C): after its frame time it leaps, at 6.25
 * pixels a frame, in the next state. */
void sor1_state_leap(uint32_t player) {
    if (!counted(player, 0x0Du)) return;
    sor1_state_set_kept(player, next(player));
    sor1_w32(player + 0x24u, 0xFFF9C000u);
}

/* @routine $001FE8
 * A player's state after a jump: after its frame time, the state $12 back. */
void sor1_state_landed(uint32_t player) {
    if (counted(player, 0x0Du)) sor1_state_kept(player, (uint8_t)((sor1_r8(player + 0x30u) & 0xFEu) - 0x12u));
}

/* @routine $002180
 * The same with a weapon, $10 back. */
void sor1_state_landed_armed(uint32_t player) {
    if (counted(player, 0x0Du)) sor1_state_go_side(player, (uint8_t)((sor1_r8(player + 0x30u) & 0xFEu) - 0x10u));
}

/* @inside $003914
 * A blow in a jump when button 4 is pressed (+$55): the state 4 on, and a cry. */
static void jump_blow(uint32_t player) {
    if ((sor1_r8(player + 0x55u) & 0x10u) == 0u) return;
    sor1_w8(player + 0x58u, sor1_r8(player + 0x58u) | 4u);
    sor1_state_kept(player, (uint8_t)((sor1_r8(player + 0x30u) & 0xFEu) + 4u));
    sor1_player_cry(player);
}

/* @routine $001FDC
 * A player's state in a jump: it falls, can be steered, and can strike. */
void sor1_state_jumping(uint32_t player) {
    sor1_gravity(player);
    sor1_jump_steer(player);
    jump_blow(player);
}

/* @routine $002174
 * The same code again, for a jump with a weapon. */
void sor1_state_jumping_armed(uint32_t player) { sor1_state_jumping(player); }

/* @routine $002FCC
 * Button 5 pressed: sound $A0 and state $10, the jump. True when it was, as
 * for the other such routines here (Z clear). */
bool sor1_jump_begin(uint32_t player) {
    if ((sor1_r8(player + 0x55u) & 0x20u) == 0u) return false;
    sor1_sound_queue(0xA0u);
    sor1_state_kept(player, 0x10u);
    return true;
}

/* @routine $003010
 * The same with a weapon: state $3C. */
bool sor1_jump_begin_armed(uint32_t player) {
    if ((sor1_r8(player + 0x55u) & 0x20u) == 0u) return false;
    sor1_sound_queue(0xA0u);
    sor1_state_go_side(player, 0x3Cu);
    return true;
}

/* @routine $002FE4
 * Button 5 while holding another: state $76, or $80 from $66 on (held from behind), which
 * +$4A tells apart. */
bool sor1_hold_vault(uint32_t player) {
    if ((sor1_r8(player + 0x55u) & 0x20u) == 0u) return false;
    const bool behind = sor1_r8(player + 0x30u) >= 0x66u;
    sor1_sound_queue(0xA0u);
    sor1_w8(player + 0x4Au, behind ? 1u : 0u);
    sor1_state_side(player, behind ? 0x80u : 0x76u);
    return true;
}

/* @routine $00322A
 * Buttons 4 and 5 together, one of them just pressed: state $20, or $4A with a weapon, 2
 * more for character 1. */
bool sor1_back_blow(uint32_t player) {
    const uint8_t held = sor1_r8(player + 0x54u), pressed = sor1_r8(player + 0x55u);
    if ((held & 0x10u) == 0u) return false;
    if ((pressed & 0x20u) == 0u && ((held & 0x20u) == 0u || (pressed & 0x10u) == 0u)) return false;
    const uint8_t state = sor1_r8(player + 0x60u) != 0u ? 0x4Au : 0x20u;
    sor1_state_kept(player, (uint8_t)(state + (sor1_r8(player + 0x50u) == 1u ? 2u : 0u)));
    return true;
}

/* @routine $003266
 * When a player's +$7C is 3, take hold of the object at +$7E: state $60 from the front (they
 * face opposite ways), $66 from behind (the same way); +$4C names it. But with its back to one
 * that faces the same way, the player's +$7D is cleared, and another player's becomes 5. */
bool sor1_hold_begin(uint32_t player) {
    if (sor1_r8(player + 0x7Cu) != 3u) return false;
    sor1_w8(player + 0x4Bu, sor1_r8(player + 0x4Bu) & 0x7Fu);
    const uint32_t other = sor1_r16(player + 0x7Eu);
    const bool left = (sor1_r16(player + 8u) & 2u) != 0u;
    const bool behind = left == ((sor1_r16(other + 8u) & 2u) != 0u);
    if (behind && left != (sor1_r16(other + 0x10u) < sor1_r16(player + 0x10u))) {
        if (sor1_r8(other) == 1u) sor1_w8(other + 0x7Du, 5u);
        sor1_w8(player + 0x7Du, 0u);
        return false;
    }
    sor1_w8(player + 0x7Du, behind ? 2u : 1u);
    sor1_w16(player + 0x4Cu, (uint16_t)other);
    sor1_state_side(player, behind ? 0x66u : 0x60u);
    sor1_w8(player + 0x63u, 3u);
    return true;
}

/* @routine $002BA8
 * Button 4 while holding another from the front: a throw (state $64 for character 2, else
 * $62 or $63, to the other side) with the pad to the player's back, else a blow: state
 * $6A, then $6C (kept at +$61), then one that ends the hold. Another player's +$7D says
 * how it is hit: 8, 12, thrown 7, or with $FFFA43 set 6 and 9. Not pressed: state $60. */
bool sor1_hold_blow(uint32_t player) {
    if ((sor1_r8(player + 0x55u) & 0x10u) == 0u) {
        sor1_state_side(player, 0x60u);
        return false;
    }
    const uint32_t other = sor1_r16(player + 0x4Cu);
    const bool is_player = sor1_r8(other) == 1u;
    const uint8_t pad = sor1_r8(player + 0x54u) & 0x0Cu, side = sor1_r8(player + 0x30u) & 1u;
    const bool back = (pad & 4u) != 0u ? side == 0u : pad != 0u && side != 0u;
    if (back) {
        const bool safe = sor1_r8(0xFFFA43u) != 0u;
        sor1_player_cry(player);
        if (is_player) sor1_w8(other + 0x7Du, safe ? 6u : 7u);
        if (sor1_r8(player + 0x50u) == 2u) {
            if (safe) sor1_w8(other + 0x7Du, 9u);
            sor1_state_side(player, 0x64u);
        } else {
            sor1_state_set(player, side != 0u ? 0x62u : 0x63u);
        }
        return true;
    }
    uint8_t state = 0x6Au, hit = 8u;
    const uint8_t flags = sor1_r8(player + 0x58u), last = sor1_r8(player + 0x61u);
    sor1_w8(player + 0x58u, flags | 0x40u);
    if ((flags & 0x40u) != 0u && last >= 0x6Au && last < 0x6Eu) {
        state = (uint8_t)(last + 2u);
        if (state >= 0x6Eu) hit = 12u;
    }
    if (is_player) sor1_w8(other + 0x7Du, hit);
    sor1_w8(player + 0x61u, state);
    sor1_state_side(player, state);
    return true;
}

/* @routine $002332
 * Button 4 while holding another from behind: state $68 and a cry; another player's +$7D
 * is 4. */
bool sor1_hold_throw(uint32_t player) {
    if ((sor1_r8(player + 0x55u) & 0x10u) == 0u) return false;
    const uint32_t other = sor1_r16(player + 0x4Cu);
    if (sor1_r8(other) == 1u) sor1_w8(other + 0x7Du, 4u);
    sor1_state_side(player, 0x68u);
    sor1_player_cry(player);
    return true;
}

/* @routine $0022A4
 * End the hold of an object of type $35, unless it is in state 10 and its +$5C names this
 * player: +$4C cleared, and the player stands. */
bool sor1_hold_lost(uint32_t player) {
    const uint32_t other = sor1_r16(player + 0x4Cu);
    if (sor1_r8(other) != 0x35u) return false;
    if (sor1_r8(other + 0x30u) == 0x0Au && sor1_r16(other + 0x5Cu) == (player & 0xFFFFu)) return false;
    sor1_w16(player + 0x4Cu, 0u);
    sor1_stand(player);
    return true;
}

/* @routine $002CA8
 * End a hold when bit 1 of the held one's +$37 is set, and clear that. */
bool sor1_hold_broken(uint32_t player) {
    const uint32_t other = sor1_r16(player + 0x4Cu);
    const uint8_t flags = sor1_r8(other + 0x37u);
    sor1_w8(other + 0x37u, flags & 0xFDu);
    if ((flags & 2u) == 0u) return false;
    sor1_w16(player + 0x4Cu, 0u);
    sor1_stand(player);
    return true;
}

/* @routine $002444
 * After its frame time, state $60 (or $61). */
void sor1_state_2444(uint32_t player) {
    if (counted(player, 0x0Du)) sor1_state_side(player, 0x60u);
}

/* @routine $002AF0
 * Struck (state $5A) for +$41 frames; then it stands, with no weapon (+$60, +$5E) and
 * bit 1 of +$59 cleared. */
void sor1_state_struck(uint32_t player) {
    sor1_frame_step(player);
    if (!counted(player, 0x41u)) return;
    sor1_w8(player + 0x59u, sor1_r8(player + 0x59u) & 0xFDu);
    sor1_w8(player + 0x60u, 0u);
    sor1_w16(player + 0x5Eu, 0u);
    sor1_state_kept(player, 2u);
}

/* @routine $0034CA
 * Knock a player into the air: bit 1 of +$59, no weapon, state $5C, 5 pixels a frame up,
 * nobody held. */
void sor1_knocked_up(uint32_t player) {
    sor1_w8(player + 0x59u, sor1_r8(player + 0x59u) | 2u);
    sor1_let_go(player);
    sor1_state_kept(player, 0x5Cu);
    sor1_w32(player + 0x24u, 0xFFFB0000u);
    sor1_clear_4c(player);
}

/* @routine $002B14
 * After +$41 frames, state $5E. */
void sor1_state_2b14(uint32_t player) {
    if (counted(player, 0x41u)) sor1_state_kept(player, 0x5Eu);
}

/* @routine $002A14
 * After +$41 frames, state $78. */
void sor1_state_2a14(uint32_t player) {
    if (counted(player, 0x41u)) sor1_state_kept(player, 0x78u);
}

/* @routine $002B20
 * A player's state that ends at frame 4: sor1_flag_start() and state $74. */
void sor1_state_2b20(uint32_t player) {
    sor1_frame_step(player);
    if (sor1_r8(player + 0x0Au) != 4u) return;
    sor1_flag_start(player);
    sor1_state_kept(player, 0x74u);
}

/* @routine $0026B0
 * A held player's state: let go (+$7D is 5) it stands; else at frame 3 state $7A, with
 * bit 7 of +$58 and 8 in +$62. */
void sor1_state_26b0(uint32_t player) {
    if (sor1_r8(player + 0x7Du) == 5u) {
        sor1_w16(player + 0x4Cu, 0u);
        sor1_state_kept(player, 2u);
        return;
    }
    sor1_frame_step(player);
    if (sor1_r8(player + 0x0Au) != 3u) return;
    sor1_w8(player + 0x58u, sor1_r8(player + 0x58u) | 0x80u);
    sor1_w8(player + 0x62u, 8u);
    sor1_state_side(player, 0x7Au);
}

/* @routine $0040A6
 * While $FFFA1A (a special attack) is set, a player that is 32 pixels or more right of the
 * screen ($160 from the camera), not in the air and not down is put on the ground at rest,
 * standing. False only when $FFFA1A is clear: the caller, sor1's player step, then goes on. */
bool sor1_player_hold_off(uint32_t player) {
    if (sor1_r8(0xFFFA1Au) == 0u) return false;
    if (sor1_r32(player + 0x24u) != 0u || (sor1_r8(player + 0x59u) & 2u) != 0u) return true;
    if (sor1_r16(player + 0x10u) < (uint16_t)(sor1_r16(0xFFE002u) + 0x160u)) return true;
    uint16_t height;
    (void)sor1_ground_here(player, &height);
    sor1_w16(player + 0x18u, height);
    sor1_stop(player);
    if ((sor1_r8(player + 0x30u) & 0xFEu) < 4u) return true;
    sor1_stand(player);
    sor1_player_clear(player);
    return true;
}

static bool within(uint16_t at, uint16_t from, uint16_t length) {
    return (int16_t)from <= (int16_t)at && (int16_t)(uint16_t)(from + length) >= (int16_t)at;
}

/* @routine $003136
 * Pick up the first of the 68 objects from $FFB900 at a player's feet: a weapon (types 8
 * to 12, free, +$50 below 3), for the one it has, or a thing of type $3F, $40, $47, $4B,
 * $4C or $4F. The thing's +$52 names the player and its +$51 is 1; state $28. */
bool sor1_pick_up(uint32_t player) {
    if ((sor1_r8(player + 0x30u) & 0xFEu) == 0x28u) return false;
    const uint16_t x = (uint16_t)(sor1_r16(player + 0x10u) - 0x14u), z = (uint16_t)(sor1_r16(player + 0x14u) - 0x10u),
                   y = (uint16_t)(sor1_r16(player + 0x18u) - 8u);
    for (uint32_t i = 0, object = 0xFFB900u; i < 68u; i++, object += 0x80u) {
        if (!within(sor1_r16(object + 0x10u), x, 0x28u) || !within(sor1_r16(object + 0x14u), z, 0x20u) ||
            !within(sor1_r16(object + 0x18u), y, 8u))
            continue;
        const uint8_t type = sor1_r8(object);
        if (type >= 8u && type < 0x0Du && sor1_r8(object + 0x51u) == 0u && sor1_r8(object + 0x50u) < 3u) {
            if (sor1_r8(player + 0x60u) != 0u) sor1_w8(sor1_r16(player + 0x5Eu) + 0x51u, 0u);
            sor1_w8(player + 0x60u, type);
            sor1_w16(player + 0x5Eu, (uint16_t)object);
        } else if (type != 0x47u && type != 0x4Bu && type != 0x4Cu && type != 0x4Fu && type != 0x3Fu && type != 0x40u) {
            continue;
        }
        sor1_w16(object + 0x52u, (uint16_t)player);
        sor1_w8(object + 0x51u, 1u);
        sor1_state_go_side(player, 0x28u);
        return true;
    }
    return false;
}

/* @routine $003028
 * Button 4, or one kept in bit 5 of +$58: pick something up, or else a blow: the state in
 * +$5D, the next after one that hit (bit 0 of +$59), up to $1E, or the first, $18. */
bool sor1_strike(uint32_t player) {
    const uint8_t flags = sor1_r8(player + 0x58u);
    if ((flags & 0x20u) != 0u) {
        sor1_w8(player + 0x58u, (flags & 0xDFu) | 2u);
        sor1_w8(player + 0x5Au, 1u);
        sor1_w8(player + 0x5Bu, 2u);
    } else if ((sor1_r8(player + 0x55u) & 0x10u) == 0u) {
        return false;
    }
    if (sor1_pick_up(player)) return true;
    const uint8_t hit = sor1_r8(player + 0x59u);
    uint8_t state = 0x20u;
    sor1_w8(player + 0x59u, hit & 0xFEu);
    if ((hit & 1u) != 0u) {
        sor1_w8(player + 0x58u, sor1_r8(player + 0x58u) & 0xFDu);
        state = (uint8_t)((sor1_r8(player + 0x5Du) & 0xFEu) + 2u);
    }
    if (state >= 0x20u) {
        sor1_w8(player + 0x5Cu, 0x10u);
        state = 0x18u;
    }
    sor1_w8(player + 0x5Du, state);
    sor1_state_kept(player, state);
    return true;
}

/* Whether one of the 32 objects from $FFB900, but type $16, is less than $90 pixels in
 * front of a player and within 12 of its depth. */
static bool someone_ahead(uint32_t player) {
    const uint16_t x = sor1_r16(player + 0x10u), z = (uint16_t)(sor1_r16(player + 0x14u) - 0x0Cu);
    const bool left = (sor1_r8(player + 0x30u) & 1u) != 0u;
    for (uint32_t i = 0, object = 0xFFB900u; i < 32u; i++, object += 0x80u) {
        const uint8_t type = sor1_r8(object);
        if (type == 0u || type == 0x16u) continue;
        const uint16_t at = sor1_r16(object + 0x10u), depth = sor1_r16(object + 0x14u);
        if (left != (at < x)) continue;
        if ((uint16_t)(left ? x - at : at - x) >= 0x90u) continue;
        if (depth >= z && depth < (uint16_t)(z + 0x18u)) return true;
    }
    return false;
}

/* @routine $003084
 * Button 4 with a weapon (+$60): pick something else up, or strike: state $48 for types
 * $A and $B, with sound $A7; for 9 with its +$54 set, or for the others but $C when
 * someone is just ahead, $46; else $44. */
bool sor1_strike_armed(uint32_t player) {
    if ((sor1_r8(player + 0x55u) & 0x10u) == 0u) return false;
    if (sor1_pick_up(player)) return true;
    const uint8_t weapon = sor1_r8(player + 0x60u);
    uint8_t state = 0x44u;
    if (weapon == 0x0Au || weapon == 0x0Bu) {
        sor1_sound_queue(0xA7u);
        state = 0x48u;
    } else if (weapon == 9u ? sor1_r8(sor1_r16(player + 0x5Eu) + 0x54u) != 0u : weapon != 0x0Cu && someone_ahead(player)) {
        state = 0x46u;
    }
    sor1_state_go_side(player, state);
    return true;
}
