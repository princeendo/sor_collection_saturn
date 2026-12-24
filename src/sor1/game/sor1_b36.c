/* Batch 36: a player's frame, by its state. */
#include "sor1_game.h"

/* @inside $00B186
 * Every dispatch by state of the original jumps through $00B186, with a table of its own in
 * A1; here each has its own switch. This one is a player's, the table at $001CE2: two numbers a
 * state, the second for the left side. $26, $2A to $2E and $86 are 0 there: no state. */
static void step(uint32_t player) {
    switch (sor1_r8(player + 0x30u) >> 1) {
    case 0x00: sor1_player_enter(player); return;
    case 0x01: sor1_state_stand(player); return;
    case 0x02: sor1_state_wait(player); return;
    case 0x03: case 0x04: case 0x05: case 0x06: case 0x07: sor1_state_walk(player); return;
    case 0x08: sor1_state_jump(player); return;
    case 0x09: sor1_state_jumping(player); return;
    case 0x0A: sor1_state_landed(player); return;
    case 0x0B: sor1_state_air(player); return;
    case 0x0C: case 0x0D: case 0x0E: sor1_state_blow(player); return;
    case 0x0F: sor1_state_last_blow(player); return;
    case 0x10: sor1_state_back_blow(player); return;
    case 0x11: case 0x26: sor1_state_leap(player); return;
    case 0x12: case 0x27: sor1_state_air_frames(player); return;
    case 0x14: sor1_state_picking(player); return;
    case 0x18: sor1_state_stand_armed(player); return;
    case 0x19: case 0x1A: case 0x1B: case 0x1C: case 0x1D: sor1_state_walk_armed(player); return;
    case 0x1E: sor1_state_jump_armed(player); return;
    case 0x1F: sor1_state_jumping_armed(player); return;
    case 0x20: sor1_state_landed_armed(player); return;
    case 0x21: sor1_air_blow(player); return;
    case 0x22: case 0x23: sor1_state_swing(player); return;
    case 0x24: case 0x25: sor1_state_swing_3(player); return;
    case 0x28: sor1_state_life(player); return;
    case 0x29: sor1_state_gravity(player); return;
    case 0x2A: sor1_state_2b14(player); return;
    case 0x2B: sor1_state_fall(player); return;
    case 0x2C: sor1_state_beaten(player); return;
    case 0x2D: sor1_state_struck(player); return;
    case 0x2E: sor1_state_gravity_2b10(player); return;
    case 0x2F: sor1_state_2b20(player); return;
    case 0x30: sor1_state_hold_front(player); return;
    case 0x31: case 0x3F: sor1_state_to_frame_2(player); return;
    case 0x32: sor1_state_to_frame_3(player); return;
    case 0x33: sor1_state_hold_behind(player); return;
    case 0x34: sor1_state_to_frame_4(player); return;
    case 0x35: case 0x36: sor1_state_2444(player); return;
    case 0x37: sor1_state_hold_last(player); return;
    case 0x38: sor1_state_frames_back(player); return;
    case 0x39: sor1_state_gravity_2a10(player); return;
    case 0x3A: sor1_state_to_frame_2_2426(player); return;
    case 0x3B: case 0x40: sor1_state_vault(player); return;
    case 0x3C: sor1_state_held_front(player); return;
    case 0x3D: sor1_state_held_behind(player); return;
    case 0x3E: sor1_state_26b0(player); return;
    case 0x41: case 0x47: sor1_state_thrown(player); return;
    case 0x42: sor1_state_slammed(player); return;
    case 0x44: sor1_state_thrown_2(player); return;
    case 0x45: sor1_state_2a14(player); return;
    case 0x46: sor1_state_held(player); return;
    case 0x48: sor1_state_2a22(player); return;
    case 0x49: sor1_state_2a6e(player); return;
    case 0x4A: sor1_state_gravity_slow_fall(player); return;
    default: sor1_outside_slice(0x001CE2u); return;
    }
}

/* @routine $001C44
 * A player's frame: its place kept where $FFFB56 points (which goes on by 4), its buttons, what hits it,
 * then the state's step, and, while it is still a player in play (type 1), its place, the ground
 * and its hit data. A player that is held off ($0040A6) only shows; one that has fallen off
 * the street does neither. */
void sor1_player_frame(uint32_t player) {
    const uint32_t places = 0xFF0000u | sor1_r16(0xFFFB56u);
    for (uint32_t i = 0; i < 12u; i += 4u) sor1_w32(places + i, sor1_r32(player + 0x10u + i));
    sor1_player_leave(player);
    sor1_player_lead(player);
    sor1_player_buttons(player);
    sor1_w8(player + 0x48u, sor1_r8(player + 9u));
    sor1_w8(player + 0x47u, sor1_r8(player + 0x0Au));
    sor1_flags_expire(player);
    sor1_answer(player);
    bool shown = sor1_player_hold_off(player);
    if (!shown) {
        sor1_special_call(player);
        sor1_player_struck(player);
        sor1_blow_mark(player);
        sor1_flag_expire(player);
        if (!sor1_player_fallen(player)) {
            step(player);
            sor1_ground_flag(player);
            sor1_fall_limit(player);
            sor1_player_move(player);
            shown = sor1_r8(player) == 1u;
            if (shown) {
                sor1_held_place(player);
                sor1_player_ground(player);
                sor1_hit_data(player);
                sor1_state_7d(player);
                sor1_state_partner(player);
                sor1_player_boxes(player);
            }
        }
    }
    if (shown) {
        sor1_panel_score(player);
        sor1_frame_mark(player);
        sor1_w8(player + 0x7Cu, 0u);
    }
    sor1_w16(0xFFFB56u, (uint16_t)(sor1_r16(0xFFFB56u) + 4u));
}
