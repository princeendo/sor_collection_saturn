/* Batch 34: a player and the ground, the special attack, and how a player enters, comes
 * back and is out. */
#include "sor1_game.h"

static bool counted(uint32_t player, uint32_t counter) {
    const uint8_t left = (uint8_t)(sor1_r8(player + counter) - 1u);
    sor1_w8(player + counter, left);
    return left == 0u;
}

static bool first(uint32_t player) { return (player & 0xFFFFu) == 0xB800u; }
static void add16(uint32_t at, uint16_t value) { sor1_w16(at, (uint16_t)(sor1_r16(at) + value)); }

/* A thrown player with +$45 set saves its fall with button 5 and up: +$46. */
static void save_fall(uint32_t player) {
    if (sor1_r8(player + 0x45u) == 0u || (sor1_r8(player + 0x55u) & 0x20u) == 0u ||
        (sor1_r8(player + 0x54u) & 1u) == 0u)
        return;
    sor1_w8(player + 0x45u, 0u);
    sor1_w8(player + 0x46u, 1u);
}

/* No ground below a player: in the states that are not in the air already it falls, in
 * state $52, without its weapon; a hold ends on both sides. */
static void step_off(uint32_t player, uint8_t state) {
    static const uint8_t air[12] = {0x52u, 0x56u, 0x72u, 0x76u, 0x80u, 0x82u, 0x84u, 0x88u, 0x8Cu, 0x90u, 0x92u, 0x94u};
    save_fall(player);
    for (uint32_t i = 0; i < 12u; i++) {
        if (state == air[i]) return;
    }
    if (sor1_r32(player + 0x24u) != 0u) return;
    const uint32_t held = sor1_r16(player + 0x4Cu);
    if (held != 0u) {
        if (sor1_r8(held) == 1u) {
            sor1_stand(held);
        } else {
            sor1_w8(player + 0x7Du, 0u);
            sor1_w8(player + 0x37u, sor1_r8(player + 0x37u) | 2u);
            sor1_w8(held + 0x37u, sor1_r8(held + 0x37u) | 4u);
        }
    }
    sor1_w32(player + 0x1Cu, 0u);
    sor1_w32(player + 0x24u, 0x00018000u);
    sor1_state_kept(player, 0x52u);
    if (sor1_r8(player + 0x60u) == 0u) return;
    sor1_w8(player + 0x60u, 0u);
    sor1_object_clear(0xFF0000u | sor1_r16(player + 0x5Eu));
    sor1_w16(player + 0x5Eu, 0u);
}

/* A fall that bounces: animation $54, and half the speed, up. */
static void rebound(uint32_t player) {
    sor1_w16(player + 8u, (uint16_t)(0x54u + (sor1_r8(player + 0x30u) & 1u) * 2u));
    sor1_w8(player + 0x0Au, 0u);
    const uint32_t speed = 0u - sor1_r32(player + 0x24u);
    sor1_w32(player + 0x24u, speed >> 1 | (speed & 0x80000000u));
    sor1_w8(player + 0x51u, 1u);
}

/* A player in the air comes down at `height`. Knocked down (states $5C, $72 and $88) it
 * bounces once and lies, state $54, for 10 frames; +$56, once, comes off its strength;
 * +$46 saves it. Beaten (state $56) the same with state $58 for 38. Else state $14, or $40
 * with a weapon. */
static void land(uint32_t player, uint8_t state) {
    if (state == 0x56u) {
        sor1_sound_queue(0xA3u);
        const uint8_t bounces = (uint8_t)(sor1_r8(player + 0x40u) + 1u);
        sor1_w8(player + 0x40u, bounces);
        if (bounces < 2u) {
            rebound(player);
            return;
        }
        sor1_w32(player + 0x24u, 0u);
        sor1_w8(player + 0x41u, 0x26u);
        sor1_state_kept(player, 0x58u);
        return;
    }
    if (state == 0x5Cu || state == 0x72u || state == 0x88u) {
        const uint8_t saved = sor1_r8(player + 0x46u);
        sor1_w8(player + 0x59u, sor1_r8(player + 0x59u) & 0xFDu);
        sor1_w8(player + 0x46u, saved & 0xFEu);
        if ((saved & 1u) == 0u) {
            const uint8_t bounces = (uint8_t)(sor1_r8(player + 0x40u) + 1u), flags = sor1_r8(player + 0x4Bu);
            sor1_w8(player + 0x40u, bounces);
            if (bounces == 1u && (flags & 4u) != 0u && sor1_player_hurt(player, sor1_r8(player + 0x56u))) {
                sor1_player_beaten(player);
                return;
            }
            sor1_sound_queue(0xA3u);
            if (bounces < 2u) {
                rebound(player);
                return;
            }
            sor1_w8(player + 0x41u, 0x0Au);
            sor1_w32(player + 0x24u, 0u);
            sor1_state_kept(player, 0x54u);
            return;
        }
    } else if (state == 0x94u) {
        const bool forward = (sor1_r8(player + 0x50u) == 2u) != ((sor1_r8(player + 0x30u) & 1u) != 0u);
        add16(player + 0x10u, forward ? 0x10u : 0xFFF0u);
    }
    sor1_w8(player + 0x4Bu, sor1_r8(player + 0x4Bu) & 0xFBu);
    sor1_w8(player + 0x56u, 0u);
    sor1_sound_queue(0xA1u);
    sor1_w32(player + 0x24u, 0u);
    if (sor1_r8(player + 0x60u) != 0u) sor1_state_go_side(player, 0x40u);
    else sor1_state_kept(player, 0x14u);
}

/* @routine $003B00
 * A player's place after its step: solid objects, the ground in depth and ahead, then
 * below. Going up it stops under ground 64 pixels above. Going down it falls, or stands on
 * the ground, which on kinds 2 and 3 moves it a pixel right or left, with a held player
 * (once a frame for two, $FFFA75). Ground of height 0 is $A0, 16 pixels back. */
void sor1_player_ground(uint32_t player) {
    uint32_t solid;
    uint16_t height;
    sor1_frame_box(player);
    (void)sor1_solid_find(player, &solid);
    sor1_depth_stop(player);
    sor1_wall_stop(player);
    const uint32_t speed = sor1_r32(player + 0x24u);
    if ((speed & 0x80000000u) != 0u) {
        if (sor1_ground(player, 0u, 0u, 0xFFC0u, &height) == 0u) {
            save_fall(player);
            return;
        }
        sor1_w32(player + 0x18u, sor1_r32(player + 0x18u) - speed);
        sor1_w32(player + 0x24u, 0u);
        return;
    }
    const uint8_t state = sor1_r8(player + 0x30u) & 0xFEu;
    const uint8_t kind = state == 0x94u ? sor1_ground(player, 0u, 0u, 0x18u, &height) : sor1_ground_here(player, &height);
    if (kind == 0u) {
        step_off(player, state);
        return;
    }
    if (kind > 1u) {
        const uint32_t move = kind == 2u ? 0x00010000u : 0xFFFF0000u;
        const uint32_t held = sor1_r16(player + 0x4Cu);
        bool moved = false;
        if (held != 0u && sor1_r8(held) == 1u) {
            const uint8_t flags = sor1_r8(0xFFFA75u);
            sor1_w8(0xFFFA75u, flags | 1u);
            moved = (flags & 1u) != 0u;
            if (!moved) sor1_w32(held + 0x10u, sor1_r32(held + 0x10u) + move);
        }
        if (!moved) sor1_w32(player + 0x10u, sor1_r32(player + 0x10u) + move);
    }
    sor1_w8(player + 0x4Bu, sor1_r8(player + 0x4Bu) & 0xFEu);
    if (height == 0u) {
        add16(player + 0x10u, 0xFFF0u);
        height = 0xA0u;
    }
    sor1_w32(player + 0x18u, (uint32_t)height << 16);
    if (speed != 0u) land(player, state);
}

/* @routine $003FCC
 * Button 6 calls the special attack when the player has strength and an attack left
 * ($FFFF21, $FFFF24), nobody's is on ($FFFA1A) and nothing forbids it ($FFFA1F, bit 0 of
 * +$4B; in stage 7 $FFFA0D, $FFFA14 and $FFFA15): $FFFA1C names the player, the enemies
 * end, the palettes are kept at $FFDD80 and, but in stage 7, the shakes stop. */
void sor1_special_call(uint32_t player) {
    const uint16_t stage = sor1_r16(0xFFFF02u);
    const uint32_t left = first(player) ? 0xFFFF21u : 0xFFFF24u;
    if ((sor1_r8(player + 0x55u) & 0x40u) == 0u || sor1_r16(player + 0x32u) == 0u) return;
    if (sor1_r8(0xFFFA1Fu) != 0u || (sor1_r8(player + 0x4Bu) & 1u) != 0u) return;
    if (stage == 6u && (sor1_r8(0xFFFA0Du) != 0u || sor1_r16(0xFFFA14u) != 0u)) return;
    if (sor1_r8(0xFFFA1Au) != 0u || sor1_r8(left) == 0u) return;
    sor1_w8(left, (uint8_t)(sor1_r8(left) - 1u));
    sor1_w8(0xFFFA1Cu, first(player) ? 0u : 1u);
    sor1_panel_counts(player);
    sor1_w8(0xFFFA51u, 0u);
    sor1_w8(0xFFFA41u, 0u);
    sor1_w16(0xFFFB40u, 0u);
    sor1_w8(0xFFFA44u, 0u);
    sor1_enemies_end();
    sor1_w16(0xFFFA1Au, 0x0101u);
    sor1_copy128(0xFFF400u, 0xFFDD80u);
    if (stage == 2u) sor1_w16(0xFFDDDAu, 0x0668u);
    if (stage == 6u) return;
    sor1_w32(0xFFE00Eu, 0u);
    sor1_w32(0xFFE10Eu, 0u);
    sor1_w32(0xFFE012u, 0u);
    sor1_w32(0xFFE112u, 0u);
    if (stage != 4u) return;
    sor1_w32(0xFFE1AAu, 0xFFFFF800u);
    sor1_w16(0xFFE1A8u, 0x1428u);
    sor1_w32(0xFFE1AEu, 0u);
}

/* @inside $004CD0
 * A player's part of the panel's map at $FF600A: its cells from the list at $004D30 or
 * $004D38, and six more. */
static void panel_start(uint32_t player) {
    const uint32_t list = first(player) ? 0x004D30u : 0x004D38u;
    const uint32_t row = first(player) ? 0xFF600Au : 0xFF603Eu, mark = first(player) ? row + 0x1Au : row - 0x0Au;
    sor1_w32(mark, 0x06DC06DDu);
    sor1_w32(mark + 0x50u, 0x06DE06DFu);
    const uint32_t end = sor1_panel_cells(list, row);
    const uint16_t cell = (uint16_t)(sor1_be16(sor1_data(list + 2u, 2u)) + 0x25u);
    sor1_w16(end + 0x5Cu, cell);
    sor1_w16(end + (first(player) ? 0x66u : 0x42u), cell);
}

/* @routine $001E0E
 * A player enters the stage, at its place in the table at $001F2C, or after a life (bit 2
 * of +$59) from height 0 at an X by the camera's: the time starts again, and, unless bit 3 of +$4B was
 * set, the enemies are thrown (sor1_enemies_throw()); all its strength, and one attack
 * ($FFFF35 more), none in stage 8. */
void sor1_player_enter(uint32_t player) {
    const uint8_t quiet = sor1_r8(player + 0x4Bu);
    sor1_w8(player + 0x4Bu, quiet & 0xF7u);
    if ((quiet & 8u) == 0u) sor1_enemies_throw();
    sor1_time_start();
    sor1_flag_start(player);
    sor1_w8(player + 0x4Bu, sor1_r8(player + 0x4Bu) | 1u);
    sor1_w8(player + 1u, sor1_r8(player + 1u) | 8u);
    const uint16_t stage = sor1_r16(0xFFFF02u);
    const uint8_t *place = sor1_data(0x001F2Cu + stage * 10u, 10u);
    const uint8_t flags = sor1_r8(player + 0x59u);
    sor1_w8(player + 0x59u, flags & 0xFBu);
    if ((flags & 4u) != 0u) {
        sor1_w8(player + 1u, sor1_r8(player + 1u) & 0xFEu);
        sor1_w16(player + 0x10u, (uint16_t)(sor1_r16(0xFFE002u) + (stage == 7u ? 0x100u : stage == 6u ? 0x30u : 0u)));
        sor1_w16(player + 0x14u, stage == 5u ? 0x68u : 0x40u);
        sor1_w16(player + 0x18u, 0u);
    } else {
        sor1_w16(player + 0x10u, sor1_be16(place));
        sor1_w16(player + 0x14u, sor1_be16(place + 2));
        sor1_w16(player + 0x18u, sor1_be16(place + 4));
    }
    if (!first(player)) add16(player + 0x14u, 0xFFE0u);
    sor1_state_next(player, sor1_be32(sor1_data(0x001F20u + sor1_r8(player + 0x50u) * 4u, 4u)), stage == 7u ? 2u : 0u,
                    first(player) ? 0u : 0x40u);
    sor1_w8(player + 0x30u, (uint8_t)(sor1_r8(player + 0x30u) + place[6]));
    sor1_w8(player + 1u, sor1_r8(player + 1u) | place[7]);
    sor1_w8(player + 0x28u, place[8]);
    sor1_w8(player + 0x51u, 1u);
    sor1_frame_time(player);
    sor1_w8(first(player) ? 0xFFFF21u : 0xFFFF24u, stage == 7u ? 0u : (uint8_t)(sor1_r8(0xFFFF35u) + 1u));
    sor1_strength_add(player, 0x50u);
    sor1_panel_counts(player);
    panel_start(player);
}

/* @routine $002B48
 * Clear a player but for its character (+$50). With a life left ($FFFF20, $FFFF23) it
 * comes back; else its object is of type 15, with bit 7 of +$4B when its score goes among
 * the best (sor1_score_best()). */
void sor1_player_again(uint32_t player) {
    const uint8_t who = sor1_r8(player + 0x50u);
    const bool alive = sor1_r8(first(player) ? 0xFFFF20u : 0xFFFF23u) != 0u;
    sor1_object_clear(player);
    sor1_w8(player + 0x50u, who);
    sor1_w8(player, alive ? 1u : 15u);
    sor1_w8(player + 1u, 1u);
    if (alive) {
        sor1_w8(player + 0x59u, 4u);
        sor1_player_enter(player);
    } else if (sor1_score_best(player, first(player) ? 0xFFFF08u : 0xFFFF10u)) {
        sor1_w8(player + 0x4Bu, 0x80u);
    }
}

/* @routine $002B3C
 * A beaten player lies for +$41 frames, then comes back or is out. */
void sor1_state_beaten(uint32_t player) {
    sor1_frame_step(player);
    if (counted(player, 0x41u)) sor1_player_again(player);
}

/* @routine $002AE0
 * After its frame time it loses a life and comes back or is out. */
void sor1_state_life(uint32_t player) {
    if (!counted(player, 0x0Du)) return;
    sor1_life_take(player);
    sor1_player_again(player);
}

/* @routine $00358C
 * A player that has fallen off the street (height $1C0 and more) cries, loses a life,
 * unless it had no strength, and comes back or is out: true (Z clear). In stage 8 it is
 * the end: $FFFA71 and a fade of $40 steps. */
bool sor1_player_fallen(uint32_t player) {
    if (sor1_r16(player + 0x18u) < 0x1C0u) return false;
    if (sor1_r16(0xFFFF02u) == 7u) {
        sor1_w8(0xFFFA71u, 1u);
        sor1_w16(0xFFFB0Cu, 0x40u);
        return false;
    }
    if (sor1_r16(player + 0x32u) == 0u) {
        sor1_player_cry_2(player);
        sor1_panel_counts(player);
    } else {
        sor1_life_take(player);
    }
    sor1_player_again(player);
    sor1_player_cry_2(player);
    return true;
}
