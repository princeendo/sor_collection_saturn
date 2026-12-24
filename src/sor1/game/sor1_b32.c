/* Batch 32: what a player on the ground can begin (blows, jumps, holds, walks), with a
 * weapon and without, and the states that end there. */
#include "sor1_game.h"

static bool counted(uint32_t player, uint32_t counter) {
    const uint8_t left = (uint8_t)(sor1_r8(player + counter) - 1u);
    sor1_w8(player + counter, left);
    return left == 0u;
}

/* The walking state for the pad (+$54): 6 and 7 to the right and left, 8 and 9 with up,
 * 12 and 13 with down; up or down alone 10 and 14, one more when the player faces left.
 * When the state before was a walk too (bit 0 of +$58), its frame and time are kept. The
 * original has a table of 16 for the pad. */
static uint8_t walk(uint32_t player, uint8_t pad) {
    const uint8_t flags = sor1_r8(player + 0x58u);
    sor1_w8(player + 0x58u, flags | 1u);
    if ((flags & 1u) != 0u) {
        sor1_w8(player + 0x58u, flags | 2u);
        sor1_w8(player + 0x5Au, sor1_r8(player + 0x0Au));
        sor1_w8(player + 0x5Bu, sor1_r8(player + 0x0Du));
    }
    const bool up = (pad & 1u) != 0u, down = (pad & 2u) != 0u;
    if ((pad & 0x0Cu) == 0u) return (uint8_t)((up ? 10u : 14u) + (sor1_r8(player + 0x30u) & 1u));
    return (uint8_t)((up ? 8u : down ? 12u : 6u) + ((pad & 0x0Cu) == 4u ? 1u : 0u));
}

/* @inside $002CD2
 * What a player on the ground does next without a weapon: a hold, a blow or a jump, or it
 * walks, or stands if its state is 6 or more. */
static void begin(uint32_t player) {
    if (sor1_hold_begin(player) || sor1_back_blow(player) || sor1_jump_begin(player) || sor1_strike(player)) return;
    const uint8_t pad = sor1_r8(player + 0x54u) & 0x0Fu;
    if (pad != 0u) sor1_state_set_kept(player, walk(player, pad));
    else if (sor1_r8(player + 0x30u) >= 6u) sor1_state_kept(player, 2u);
}

/* @inside $002D20
 * The same with a weapon: states $30 to $3B. It has lost the weapon when that (+$5E) is not
 * in state 4 or names another (+$52): then it walks without. */
static void begin_armed(uint32_t player) {
    if (sor1_hold_begin(player) || sor1_back_blow(player) || sor1_jump_begin_armed(player) || sor1_strike_armed(player)) return;
    const uint32_t weapon = sor1_r16(player + 0x5Eu);
    const uint8_t pad = sor1_r8(player + 0x54u) & 0x0Fu;
    if (sor1_r8(weapon + 0x30u) == 4u && sor1_r16(weapon + 0x52u) == (player & 0xFFFFu)) {
        if (pad == 0u) sor1_state_go_side(player, 0x30u);
        else sor1_state_go(player, (uint8_t)(walk(player, pad) + 44u));
        return;
    }
    sor1_w8(player + 0x60u, 0u);
    sor1_w16(player + 0x5Eu, 0u);
    if (pad != 0u) sor1_state_set_kept(player, walk(player, pad));
    else if (sor1_r8(player + 0x30u) >= 6u) sor1_state_kept(player, 2u);
}

static void begin_any(uint32_t player) {
    if (sor1_r8(player + 0x60u) != 0u) begin_armed(player);
    else begin(player);
}

/* @routine $001F7C
 * Standing: after its frame time state 4. */
void sor1_state_stand(uint32_t player) {
    sor1_w32(player + 0x24u, 0u);
    if (counted(player, 0x0Du)) sor1_state_kept(player, 4u);
    else begin(player);
}

/* @routine $001F8E
 * State 4, an animation while it waits: to state 2 at frame 2 (11 for character 1). */
void sor1_state_wait(uint32_t player) {
    sor1_w32(player + 0x24u, 0u);
    sor1_frame_step(player);
    if (sor1_r8(player + 0x0Au) == (sor1_r8(player + 0x50u) == 1u ? 11u : 2u)) sor1_state_kept(player, 2u);
    else begin(player);
}

/* @routine $001FB0
 * Walking. */
void sor1_state_walk(uint32_t player) {
    sor1_w32(player + 0x24u, 0u);
    sor1_state_speed(player);
    sor1_frame_step(player);
    begin(player);
}

/* @routine $00201E
 * A blow (states $18 to $1D): one that hits (+$7C is 2) sets bit 0 of +$59 and 10 in +$5C;
 * button 4 in states $18 and $19 asks for the next (bit 5 of +$58), and one that missed
 * then goes faster (+$C, +$D). It ends at frame 3, or 6 for character 1 from $1C on. */
void sor1_state_blow(uint32_t player) {
    sor1_frame_step(player);
    sor1_frame1_sound(player);
    if (sor1_r8(player + 0x7Cu) == 2u) {
        sor1_w8(player + 0x59u, sor1_r8(player + 0x59u) | 1u);
        sor1_w8(player + 0x5Cu, 0x0Au);
    }
    const uint8_t state = sor1_r8(player + 0x30u), frame = sor1_r8(player + 0x0Au);
    if (state < 0x1Au && (sor1_r8(player + 0x55u) & 0x10u) != 0u) {
        const uint8_t flags = sor1_r8(player + 0x58u);
        sor1_w8(player + 0x58u, flags | 0x20u);
        if ((flags & 0x20u) == 0u && (sor1_r8(player + 0x59u) & 1u) == 0u) {
            sor1_w8(player + 0x0Cu, 6u);
            sor1_w8(player + 0x0Du, frame == 1u ? 1u : 2u);
        }
    }
    sor1_turn(player);
    if (frame == (sor1_r8(player + 0x50u) == 1u && state >= 0x1Cu ? 6u : 3u)) begin(player);
}

/* Character 2 leaves the ground backwards, once (+$24 is 0), and falls. */
static void leap_back(uint32_t player) {
    if (sor1_r32(player + 0x24u) == 0u) {
        sor1_w32(player + 0x24u, 0xFFF90000u);
        sor1_w32(player + 0x1Cu, (sor1_r8(player + 0x30u) & 1u) != 0u ? 0x7000u : 0xFFFF9000u);
    }
    sor1_gravity_slow_fall(player);
}

/* @routine $002096
 * The last blow of a row (state $1E): it ends at frame 4. Character 2 leaps from
 * frame 3. */
void sor1_state_last_blow(uint32_t player) {
    sor1_frame_step(player);
    sor1_frame1_sound(player);
    const uint8_t frame = sor1_r8(player + 0x0Au);
    if (sor1_r8(player + 0x50u) == 2u) {
        if (frame >= 3u) leap_back(player);
    } else if (frame == 4u) {
        begin(player);
    }
}

/* @routine $0020EC
 * The blow to the back (state $20): it ends at frame 3. */
void sor1_state_back_blow(uint32_t player) {
    sor1_frame_step(player);
    sor1_frame1_sound(player);
    if (sor1_r8(player + 0x0Au) == 3u) begin(player);
}

/* @routine $00212C
 * Picking something up (state $28): it ends after its frame time. */
void sor1_state_picking(uint32_t player) {
    if (counted(player, 0x0Du)) begin_any(player);
}

/* @routine $002140
 * Standing with a weapon. */
void sor1_state_stand_armed(uint32_t player) {
    sor1_w32(player + 0x24u, 0u);
    begin_armed(player);
}

/* @routine $002148
 * Walking with a weapon. */
void sor1_state_walk_armed(uint32_t player) {
    sor1_w32(player + 0x24u, 0u);
    sor1_state_speed(player);
    sor1_frame_step(player);
    begin_armed(player);
}

static void swing(uint32_t player, uint8_t last) {
    sor1_frame_step(player);
    const uint32_t weapon = sor1_r16(player + 0x5Eu);
    const uint8_t frame = sor1_r8(player + 0x0Au), type = sor1_r8(weapon);
    if (frame == 1u && (sor1_r8(player + 0x30u) & 0xFEu) == 0x44u && sor1_r8(weapon + 0x51u) != 0u &&
        (type == 8u || type == 0x0Cu)) {
        sor1_w8(weapon + 0x51u, 3u);
        sor1_w8(player + 0x60u, 0u);
        sor1_sound_queue(0xA8u);
    } else if (frame == 1u && sor1_r8(player + 0x47u) != 1u) {
        sor1_sound_queue(0xA6u);
    }
    if (frame == last) begin_any(player);
}

/* @routine $0021E6
 * A blow with a weapon (states $44 and $46), to frame 2. At frame 1 of state $44 a weapon of type 8 or 12
 * leaves the hand (its +$51 is 3) with sound $A8; else sound $A6 as frame 1 begins. */
void sor1_state_swing(uint32_t player) { swing(player, 2u); }

/* @routine $00225C
 * The same to frame 3 (states $48 and $4A). */
void sor1_state_swing_3(uint32_t player) { swing(player, 3u); }

/* @routine $0023B4
 * A state that ends at frame 2. */
void sor1_state_to_frame_2(uint32_t player) {
    sor1_frame_step(player);
    if (sor1_r8(player + 0x0Au) == 2u) begin_any(player);
}

/* @routine $002426
 * The same code again. */
void sor1_state_to_frame_2_2426(uint32_t player) { sor1_state_to_frame_2(player); }

/* @routine $0023B8
 * A state that ends at frame 3. */
void sor1_state_to_frame_3(uint32_t player) {
    sor1_frame_step(player);
    if (sor1_r8(player + 0x0Au) == 3u) begin_any(player);
}

/* @routine $0023F8
 * A state that goes back a frame every 2, to frame 1, and ends. */
void sor1_state_frames_back(uint32_t player) {
    if (!counted(player, 0x0Du)) return;
    const uint8_t frame = sor1_r8(player + 0x0Au);
    if (frame == 1u) {
        begin_any(player);
        return;
    }
    sor1_w8(player + 0x0Au, (uint8_t)(frame - 1u));
    sor1_w8(player + 0x0Du, 2u);
    sor1_w8(player + 0x51u, 1u);
}

/* @routine $002452
 * The last blow of a hold (state $6E): a held player's +$7D is 12; it lets go at frame 2,
 * where it ends.
 * Character 2 leaps from frame 3. */
void sor1_state_hold_last(uint32_t player) {
    sor1_frame_step(player);
    sor1_player_frame_sound(player);
    const uint32_t held = sor1_r16(player + 0x4Cu);
    const uint8_t frame = sor1_r8(player + 0x0Au);
    if (held != 0u && sor1_r8(held) == 1u) sor1_w8(held + 0x7Du, 12u); /* at 0 the original reads a 0 */
    if (sor1_r8(player + 0x50u) == 2u) {
        if (frame < 3u) return;
        sor1_w16(player + 0x4Cu, 0u);
        leap_back(player);
    } else if (frame == 2u) {
        sor1_w16(player + 0x4Cu, 0u);
        begin_any(player);
    }
}
