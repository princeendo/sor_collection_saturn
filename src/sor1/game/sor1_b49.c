/* Batch 49: the last boss when he fights. */
#include "sor1_game.h"

enum { ANIMATIONS = 0x03468A, HIT_TILE = 0x23B6, FIRE_TILE = 0x22EC, DASH_TILE = 0x225C };
/* He stays between these depths. */
enum { DEPTH_MIN = 0x28000, DEPTH_MAX = 0x708000 };

static void set_sub(uint32_t object, uint8_t sub) { sor1_w8(object + 0x5Bu, sub); }
static void set_state(uint32_t object, uint8_t state) {
    set_sub(object, 0u);
    sor1_w8(object + 0x30u, state);
}
static void flags_on(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) | bits); }
static void frames_stop(uint32_t object) { sor1_w8(object + 1u, sor1_r8(object + 1u) & 0xFBu); }
static void let_go(uint32_t object) { sor1_w8(object + 0x37u, sor1_r8(object + 0x37u) | 2u); }
static uint32_t held(uint32_t object) { return sor1_r16(object + 0x5Cu); }
static bool faces_left(uint32_t object) { return (sor1_r8(object + 9u) & 2u) != 0u; }
static void negate(uint32_t at) { sor1_w32(at, 0u - sor1_r32(at)); }
static void add_to(uint32_t at, uint32_t from) { sor1_w32(at, sor1_r32(at) + sor1_r32(from)); }
static void frame_next(uint32_t object) { sor1_w8(object + 0x0Au, sor1_r8(object + 0x0Au) + 1u); }

/* Count the word at `at` down; true at 0. */
static bool counted(uint32_t at) {
    const uint16_t left = (uint16_t)(sor1_r16(at) - 1u);
    sor1_w16(at, left);
    return left == 0u;
}

/* Take `amount` from his strength; true when none is left, and he goes to state $E. */
static bool weaker(uint32_t object, int16_t amount) {
    const int32_t left = (int16_t)sor1_r16(object + 0x32u) - amount;
    sor1_w16(object + 0x32u, (uint16_t)left);
    if (left > 0) return false;
    set_state(object, 0x0Eu);
    return true;
}

/* Stand on the ground; its kind. */
static uint8_t on_ground(uint32_t object) {
    uint16_t height;
    const uint8_t ground = sor1_ground_here(object, &height);
    sor1_w16(object + 0x18u, height);
    sor1_w16(object + 0x1Au, 0u);
    return ground;
}

/* Whether he is near the picture's edge or off it. */
static bool at_edge(uint32_t object) {
    const uint16_t x = sor1_r16(object + 0x28u);
    return x < 0xB8u || x >= 0x188u;
}

static void wait_near(uint32_t object) {
    sor1_w16(object + 0x54u, 0x0Au);
    frames_stop(object);
    sor1_w8(object + 0x30u, 3u);
}

/* Shake a pixel (+$5E) from side to side. */
static void shake(uint32_t object) {
    const uint16_t step = sor1_r16(object + 0x5Eu);
    sor1_w16(object + 0x10u, (uint16_t)(sor1_r16(object + 0x10u) + step));
    sor1_w16(object + 0x5Eu, (uint16_t)(0u - step));
}

static void hurt_pose(uint32_t object, uint8_t sub) {
    sor1_tile_animation(object, HIT_TILE, faces_left(object) ? 0x12u : 0x10u);
    sor1_w16(object + 0x54u, 0x0Au);
    set_sub(object, sub);
    sor1_w16(object + 0x5Eu, 1u);
}

/* State 0: begins, and after a fall gets up (from +$5B 1). */
static void starts(uint32_t object) {
    const uint8_t sub = sor1_r8(object + 0x5Bu);
    if (sub == 2u) {
        if (!counted(object + 0x54u)) return;
        sor1_dash(object);
        wait_near(object);
        return;
    }
    if (sub == 0u) {
        sor1_w8(0xFFFA77u, 1u);
        sor1_w16(0xFFF50Eu, 0x0Cu);
        sor1_w16(0xFFF502u, (uint16_t)object);
        sor1_w8(0xFFFA56u, 0u);
        sor1_strength_13ebc(object);
    }
    frames_stop(object);
    flags_on(object, 8u);
    sor1_w16(object + 0x54u, 5u);
    set_sub(object, 2u);
    sor1_w32(object + 4u, ANIMATIONS);
    sor1_tile_animation(object, HIT_TILE, 0x18u);
    sor1_w8(object + 0x0Au, sor1_r8(object + 0x0Au) + 2u);
    sor1_aim_turn(object);
}

/* State 2: a blow in a short slide; then away (5), or, on the screen, 1 time in 4 to the back (7). */
static void strikes(uint32_t object) {
    const uint8_t sub = sor1_r8(object + 0x5Bu);
    if (sub == 0u) {
        frames_stop(object);
        sor1_w16(object + 8u, 0x0Cu);
        sor1_aim_turn(object);
        sor1_tile_animation(object, DASH_TILE, sor1_r16(object + 8u));
        sor1_w32(object + 0x20u, 0u);
        sor1_w32(object + 0x1Cu, faces_left(object) ? 0xFFEE0000u : 0x120000u);
        sor1_w32(object + 0x5Eu, faces_left(object) ? 0x20000u : 0xFFFE0000u);
        sor1_w16(object + 0x54u, 5u);
        set_sub(object, 1u);
        return;
    }
    const bool over = counted(object + 0x54u);
    if (sub == 1u) {
        if (over) {
            sor1_w16(object + 0x54u, 6u);
            set_sub(object, 2u);
            return;
        }
        add_to(object + 0x1Cu, object + 0x5Eu);
        sor1_touched_13ed8(object);
        sor1_move(object);
        return;
    }
    if (over) {
        set_state(object, 5u);
        if (sor1_on_screen(object)) {
            if ((sor1_random() & 3u) != 0u) return;
            sor1_w8(object + 0x30u, 7u);
        }
    }
    sor1_touched_13ed8(object);
}

/* State 3: waits; what comes next is by the distance, the time and chance. */
static void waits(uint32_t object) {
    uint16_t far_x;
    if (!sor1_on_screen(object)) {
        set_state(object, (sor1_random() & 1u) == 0u ? 6u : 4u);
        return;
    }
    (void)sor1_aim_far(object, 0x50u, 0x10u, &far_x);
    if (far_x < 0x80u) {
        set_state(object, 6u);
    } else if (counted(object + 0x54u)) {
        set_state(object, 7u);
    } else {
        sor1_touched_13ed8(object);
        sor1_aim_turn(object);
    }
}

/* State 4: runs across, away from the player's depth, and strikes when near. */
static void crosses(uint32_t object) {
    const uint8_t sub = sor1_r8(object + 0x5Bu);
    if (sub == 0u) {
        bool low;
        flags_on(object, 4u);
        sor1_aim_dash(object);
        sor1_toward(object);
        (void)sor1_screen_part(held(object), &low);
        sor1_w32(object + 0x20u, low ? 0x80000u : 0xFFF80000u);
        set_sub(object, 1u);
        return;
    }
    if (sub == 2u) {
        wait_near(object);
        return;
    }
    sor1_move(object);
    const int32_t depth = (int32_t)sor1_r32(object + 0x14u);
    if (depth <= 0x30000 || depth >= DEPTH_MAX) {
        sor1_w32(object + 0x14u, depth <= 0x30000 ? 0x30000u : DEPTH_MAX);
        sor1_w32(object + 0x20u, 0u);
    }
    const uint16_t x = sor1_r16(object + 0x28u);
    if ((int16_t)sor1_r16(object + 0x1Cu) < 0 ? x < 0xB8u : x >= 0x188u) {
        sor1_aim_turn(object);
        sor1_w32(object + 0x20u, 0x80000u);
        sor1_toward(object);
        wait_near(object);
        return;
    }
    uint16_t far_x;
    if (sor1_aim_far(object, 0x50u, 0x10u, &far_x) == 0u) {
        set_state(object, 2u);
    } else {
        sor1_touched_13ed8(object);
    }
}

/* State 5: runs away, for 39 calls at most. */
static void runs_away(uint32_t object) {
    if (sor1_r8(object + 0x5Bu) == 0u) {
        sor1_dash(object);
        negate(object + 0x1Cu);
        sor1_w32(object + 0x20u, 0u);
        sor1_w16(object + 0x54u, 0x28u);
        set_sub(object, 1u);
    }
    if (at_edge(object) || counted(object + 0x54u)) {
        sor1_aim_word(object);
        sor1_w16(object + 0x54u, 0x0Au);
        sor1_w8(object + 0x30u, 1u);
        return;
    }
    sor1_touched_13ed8(object);
    sor1_move(object);
}

/* State 6: runs at the player, and strikes when near. */
static void runs_at(uint32_t object) {
    if (sor1_r8(object + 0x5Bu) == 0u) {
        sor1_aim_dash(object);
        set_sub(object, 1u);
        return;
    }
    uint16_t far_x;
    const uint8_t far = sor1_aim_far(object, 0x40u, 0x10u, &far_x);
    if (far == 0u) {
        set_state(object, 2u);
        return;
    }
    if ((far & 1u) != 0u) add_to(object + 0x14u, object + 0x20u);
    if ((far & 2u) != 0u) add_to(object + 0x10u, object + 0x1Cu);
    if ((int32_t)sor1_r32(object + 0x14u) <= DEPTH_MIN) sor1_w32(object + 0x14u, DEPTH_MIN);
    sor1_aim_turn(object);
    sor1_toward(object);
    sor1_touched_13ed8(object);
}

/* State 7: runs to the back, and shoots from there, a frame every 2 calls and a shot every 4. */
static void shoots(uint32_t object) {
    switch (sor1_r8(object + 0x5Bu)) {
    case 0u:
        sor1_aim_dash(object);
        sor1_w32(object + 0x20u, 0xFFF80000u);
        sor1_w32(object + 0x1Cu, 0u);
        set_sub(object, 1u);
        break;
    case 1u:
        if ((int32_t)sor1_r32(object + 0x14u) > DEPTH_MIN) {
            sor1_move(object);
            sor1_touched_13ed8(object);
            return;
        }
        sor1_w32(object + 0x14u, DEPTH_MIN);
        flags_on(object, 4u);
        sor1_tile_animation(object, FIRE_TILE, faces_left(object) ? 6u : 4u);
        sor1_w16(object + 0x54u, 0x15u);
        set_sub(object, 2u);
        sor1_w8(object + 0x5Au, 0xFFu);
        break;
    case 2u:
        if (!counted(object + 0x54u)) {
            if (sor1_r16(object + 0x54u) <= 0x11u) frames_stop(object);
            sor1_touched_13ed8(object);
            return;
        }
        sor1_tile_animation(object, FIRE_TILE, (int32_t)(sor1_r32(held(object) + 0x10u) - sor1_r32(object + 0x10u)) < 0 ? 0x0Au : 8u);
        frames_stop(object);
        sor1_w16(object + 0x54u, 0x10u);
        sor1_w16(object + 0x56u, 2u);
        set_sub(object, 3u);
        break;
    default:
        if (counted(object + 0x56u)) {
            sor1_w16(object + 0x56u, 2u);
            if (counted(object + 0x54u)) {
                sor1_aim_dash(object);
                set_state(object, 4u);
                return;
            }
            frame_next(object);
            const uint8_t frame = sor1_r8(object + 0x0Au);
            if ((int8_t)frame >= 0x0C) sor1_w16(object + 0x0Eu, (frame & 1u) != 0u ? DASH_TILE : FIRE_TILE);
        }
        sor1_make_36_37(object);
        sor1_touched_13ed8(object);
        break;
    }
}

/* State 8: hit, he shakes for 9 calls, and runs away. */
static void is_hit(uint32_t object) {
    if (sor1_r8(object + 0x5Bu) == 0u) {
        frames_stop(object);
        hurt_pose(object, 1u);
    } else if (counted(object + 0x54u)) {
        set_state(object, 5u);
    } else {
        shake(object);
    }
}

/* @inside $01292E
 * An object thrown up: it moves, +$5E and +$62 added to its speeds in X and height, until it stops rising; then step 2 (+$5B). */
void sor1_rise_step(uint32_t object) {
    if ((int32_t)sor1_r32(object + 0x24u) <= 0) {
        add_to(object + 0x1Cu, object + 0x5Eu);
        add_to(object + 0x24u, object + 0x62u);
        sor1_move(object);
        return;
    }
    sor1_w32(object + 0x24u, 0u);
    sor1_w32(object + 0x62u, 0xC000u);
    frame_next(object);
    set_sub(object, 2u);
}

/* @inside $0137CA
 * Step 2, sor1_bounce() until it lies; then 6 calls of step 3. The code for the pair at $014B66 is the same. */
void sor1_bounce_step(uint32_t object) {
    sor1_bounce(object);
    if (sor1_r8(object + 0x5Bu) == 2u) return;
    sor1_w16(object + 0x54u, 6u);
    set_sub(object, 3u);
    sor1_w32(object + 0x24u, 0u);
}

/* State 9: thrown (sor1_thrown_away()), he falls, jumps on the floor, lies, and gets up. */
static void falls(uint32_t object) {
    switch (sor1_r8(object + 0x5Bu)) {
    case 0u:
        sor1_list_join(object);
        frames_stop(object);
        sor1_tile_animation(object, HIT_TILE, (int16_t)sor1_r16(object + 0x1Cu) < 0 ? 0x18u : 0x1Au);
        sor1_w32(object + 0x62u, 0x12000u);
        sor1_w32(object + 0x20u, 0u);
        set_sub(object, 1u);
        break;
    case 1u: sor1_rise_step(object); break;
    case 2u: sor1_bounce_step(object); break;
    default:
        sor1_wait_state_a(object);
        if (sor1_r8(object + 0x30u) != 0x0Au) return;
        set_state(object, 0u);
        set_sub(object, 1u);
        break;
    }
}

/* What the player who holds him does (that one's +$7D, 0 to $B in the original's table; 12 does
 * nothing here, D-144). */
static void held_step(uint32_t object, uint32_t player) {
    switch (sor1_r8(player + 0x7Du)) {
    case 0u:
        sor1_w8(player + 0x7Cu, 0u);
        sor1_w16(player + 0x7Eu, 0u);
        set_state(object, 5u);
        break;
    case 3u:
        sor1_hurt_by(object, player);
        if (sor1_r8(object + 0x30u) == 0x0Eu) {
            let_go(object);
        } else {
            set_sub(object, 2u);
        }
        break;
    case 4u:
        sor1_w16(object + 0x54u, 6u);
        set_sub(object, 4u);
        break;
    case 5u:
    case 7u: set_state(object, 0x0Cu); break;
    case 6u: set_state(object, 0x0Bu); break;
    case 9u: sor1_w16(object + 0x54u, 8u); break;
    default: break;
    }
}

/* State $A: a player holds him. Another one's blow or a thing thrown sets him free. */
static void is_held(uint32_t object) {
    const uint32_t player = held(object);
    switch (sor1_r8(object + 0x5Bu)) {
    case 0u: {
        sor1_aim_dash(object);
        sor1_toward(object);
        frames_stop(object);
        sor1_w16(object + 0x54u, 0x28u);
        set_sub(object, 1u);
        sor1_place_3e(object);
        const bool left = faces_left(sor1_r16(object + 0x3Eu));
        sor1_w8(object + 9u, (uint8_t)((sor1_r8(object + 9u) & 0xFDu) | (left ? 0u : 2u)));
        sor1_w16(object + 0x10u, (uint16_t)(sor1_r16(object + 0x10u) + (left ? 0xFFE8u : 0x18u)));
        (void)on_ground(object);
        break;
    }
    case 1u: {
        if (sor1_r8(player + 0x7Du) != 9u && counted(object + 0x54u)) {
            let_go(object);
            set_state(object, 5u);
            return;
        }
        const uint8_t touch = sor1_touch(object);
        const uint32_t other = sor1_r16(object + 0x3Eu);
        if (touch == 5u || touch == 2u) {
            sor1_sound_queue(0xB2u);
            sor1_w16(object + 0x32u, (uint16_t)(sor1_r16(object + 0x32u) - 1u));
            sor1_w8(other + 0x7Cu, 0u);
            let_go(object);
            set_state(object, 9u);
            sor1_thrown_away(object);
            return;
        }
        if (touch == 3u && other != player) sor1_w32(other + 0x7Cu, 0u);
        held_step(object, player);
        break;
    }
    case 2u:
        sor1_sound_queue(0xB2u);
        hurt_pose(object, 3u);
        break;
    case 3u:
        if (counted(object + 0x54u)) {
            set_sub(object, 0u);
        } else {
            shake(object);
        }
        break;
    default:
        if (!counted(object + 0x54u)) return;
        let_go(object);
        set_state(object, 9u);
        sor1_thrown_away(object);
        sor1_hurt_by(object, player);
        break;
    }
}

/* Whether bit 2 of +$37 was set; it is cleared. */
static bool freed(uint32_t object) {
    const uint8_t flags = sor1_r8(object + 0x37u);
    sor1_w8(object + 0x37u, flags & 0xFBu);
    return (flags & 4u) != 0u;
}

/* @inside $013218
 * A boss held from behind, with animation `offset`, or the one after it when the player faces left, until
 * the player throws him (+$7D 6: state `thrown`) or lets him go (state `away`). The code for the
 * pair at $014EA2 is the same. */
void sor1_held_behind(uint32_t object, uint16_t tile, uint16_t offset, uint8_t thrown, uint8_t away) {
    const uint32_t player = held(object);
    if (sor1_r8(object + 0x5Bu) == 0u) {
        const bool left = faces_left(player);
        frames_stop(object);
        sor1_w16(object + 0x58u, left ? 1u : 0xFFFFu);
        sor1_tile_animation(object, tile, (uint16_t)(offset + (left ? 2u : 0u)));
        sor1_place_3e(object);
        sor1_held_offset(object, 0u, left ? 1 : -1);
        sor1_w32(object + 0x20u, 0u);
        sor1_w16(object + 0x54u, 0x1Eu);
        set_sub(object, 1u);
        return;
    }
    const bool over = freed(object) || counted(object + 0x54u);
    const uint8_t does = sor1_r8(player + 0x7Du);
    if (!over && does == 2u) return;
    set_state(object, !over && does == 6u ? thrown : away);
}

/* @inside $0132B2
 * A boss thrown over the shoulder, with animation `offset` or the one after it: step 0, to the place
 * where the player has him, and step 1, up and over. The code for the pair at $014F46 is the
 * same. */
void sor1_thrown_over(uint32_t object, uint16_t tile, uint16_t offset) {
    if (sor1_r8(object + 0x5Bu) == 0u) {
        const uint32_t player = held(object);
        const bool left = faces_left(player) != (sor1_r8(player + 0x50u) == 2u);
        frames_stop(object);
        sor1_w16(object + 0x58u, left ? 0xFFFFu : 1u);
        sor1_tile_animation(object, tile, (uint16_t)(offset + (left ? 2u : 0u)));
        frame_next(object);
        set_sub(object, 1u);
        sor1_list_join(object);
        sor1_place_3e(object);
        sor1_held_offset(object, 2u, left ? -1 : 1);
        sor1_w32(object + 0x20u, 0u);
        sor1_w32(object + 0x24u, 0xFFF60000u);
        sor1_w32(object + 0x62u, 0x12000u);
        sor1_w32(object + 0x1Cu, left ? 0xFFFC0000u : 0x40000u);
        sor1_w32(object + 0x5Eu, left ? 0xFFFFC000u : 0x4000u);
        return;
    }
    if ((int16_t)sor1_r16(object + 0x24u) < 0) {
        add_to(object + 0x24u, object + 0x62u);
        add_to(object + 0x1Cu, object + 0x5Eu);
        sor1_move(object);
        return;
    }
    const bool back = (int16_t)sor1_r16(object + 0x58u) < 0;
    sor1_w32(object + 0x1Cu, back ? 0xFFFC0000u : 0x40000u);
    sor1_w16(object + 0x10u, (uint16_t)(sor1_r16(object + 0x10u) + (back ? 0xFFD0u : 0x30u)));
    sor1_w32(object + 0x24u, 0x28000u);
    sor1_w32(object + 0x62u, 0x12000u);
    frame_next(object);
    set_sub(object, 2u);
}

/* State $C: thrown over the shoulder, and down on his back. */
static void is_thrown(uint32_t object) {
    switch (sor1_r8(object + 0x5Bu)) {
    case 0u:
    case 1u: sor1_thrown_over(object, HIT_TILE, 0x1Cu); break;
    case 2u:
        if ((int16_t)sor1_r16(object + 0x18u) < 0xA8) {
            add_to(object + 0x24u, object + 0x62u);
        } else {
            sor1_w32(object + 0x18u, 0xA80000u);
            sor1_shake_start();
            sor1_w32(object + 0x24u, 0xFFFD0000u);
            sor1_w16(object + 0x54u, 0u);
            set_sub(object, 3u);
        }
        sor1_move(object);
        break;
    case 3u:
        sor1_bounce(object);
        if (sor1_r16(object + 0x54u) != 0x1Eu) return;
        sor1_list_leave(object);
        if (weaker(object, 4)) return;
        sor1_w32(object + 0x1Cu, (uint32_t)((int32_t)sor1_r32(object + 0x1Cu) >> 1));
        sor1_w16(object + 0x54u, 5u);
        set_sub(object, 4u);
        break;
    default:
        if (!counted(object + 0x54u)) {
            sor1_move(object);
            return;
        }
        (void)freed(object);
        set_state(object, 0u);
        set_sub(object, 1u);
        break;
    }
}

/* State $D: thrown backwards: he goes with the player's frames (+$A), falls on frame 3, and flies on. */
static void is_thrown_back(uint32_t object) {
    const uint8_t frame = sor1_r8(held(object) + 0x0Au), sub = sor1_r8(object + 0x5Bu);
    const int16_t way = (int16_t)sor1_r16(object + 0x58u);
    if (sub == 0u) {
        if (frame == 0u) return;
        sor1_w8(object + 0x5Au, frame);
        sor1_w16(object + 0x0Eu, HIT_TILE);
        frame_next(object);
        set_sub(object, 1u);
        sor1_held_offset(object, 1u, way);
        return;
    }
    if (sub == 1u) {
        if (frame == sor1_r8(object + 0x5Au)) return;
        sor1_w8(object + 0x5Au, frame);
        if (frame == 3u) {
            sor1_shake_start();
            sor1_sound_queue(0xA3u);
            sor1_w16(object + 0x54u, 0x0Au);
            set_sub(object, 2u);
        } else {
            frame_next(object);
            if (sor1_r8(object + 0x0Au) >= 2u) sor1_w8(object + 0x0Au, 2u);
        }
        sor1_held_offset(object, 1u, way);
        return;
    }
    if (!counted(object + 0x54u)) return;
    const bool left = !faces_left(object);
    sor1_w32(object + 0x24u, 0xFFFA0000u);
    sor1_w32(object + 0x62u, 0x8000u);
    sor1_w32(object + 0x1Cu, left ? 0xFFFA0000u : 0x60000u);
    sor1_w32(object + 0x5Eu, left ? 0xFFFFE000u : 0x2000u);
    (void)freed(object);
    set_state(object, 9u);
    (void)weaker(object, 5);
}

/* State $E: beaten: he flies in a bow, breaking, falls, stands up once more, and falls for good; the
 * player at +$5C gets entry $B of the scores, and the stage's end is set ($FFFB0C, $FFFA71). */
static void is_beaten(uint32_t object) {
    switch (sor1_r8(object + 0x5Bu)) {
    case 0u:
        sor1_w8(0xFFFA79u, 1u);
        sor1_enemies_beat();
        sor1_sound_queue(0xB2u);
        frames_stop(object);
        sor1_w32(object + 0x20u, 0u);
        sor1_w32(object + 0x5Eu, 0u);
        sor1_w32(object + 0x62u, 0xF00u);
        sor1_w32(object + 0x1Cu, 0x70000u);
        sor1_w32(object + 0x24u, 0xFFFC0000u);
        sor1_tile_animation(object, HIT_TILE, 0x12u);
        sor1_aim_turn(object);
        sor1_toward(object);
        negate(object + 0x1Cu);
        set_sub(object, 1u);
        break;
    case 1u:
        if (at_edge(object)) sor1_w32(object + 0x1Cu, 0u);
        if ((int32_t)sor1_r32(object + 0x24u) <= 0) {
            add_to(object + 0x24u, object + 0x62u);
            sor1_burst_step(object);
            sor1_move(object);
            return;
        }
        sor1_w32(object + 0x1Cu, 0u);
        sor1_w32(object + 0x62u, 0x3000u);
        sor1_tile_animation(object, HIT_TILE, 0x18u);
        frame_next(object);
        sor1_aim_turn(object);
        set_sub(object, 2u);
        break;
    case 2u:
        if ((int16_t)sor1_r16(object + 0x18u) < 0xA8) {
            add_to(object + 0x24u, object + 0x62u);
            if ((int32_t)sor1_r32(object + 0x24u) > 0x40000) sor1_w32(object + 0x24u, 0x40000u);
            sor1_burst_step(object);
        } else {
            sor1_w32(object + 0x18u, 0xA80000u);
            sor1_sound_queue(0xA3u);
            sor1_w32(object + 0x24u, 0xFFFC0000u);
            sor1_w32(object + 0x62u, 0x8000u);
            set_sub(object, 3u);
        }
        sor1_move(object);
        break;
    case 3u: {
        uint16_t height;
        const int32_t speed = (int32_t)sor1_r32(object + 0x24u);
        if (sor1_ground_here(object, &height) == 0u) {
            add_to(object + 0x24u, object + 0x62u);
            sor1_move(object);
            return;
        }
        sor1_w16(object + 0x18u, height);
        sor1_w16(object + 0x1Au, 0u);
        sor1_sound_queue(0xA3u);
        if (speed >= 0x8000) {
            sor1_w32(object + 0x24u, 0u - (uint32_t)(speed >> 1));
            sor1_move(object);
            return;
        }
        sor1_w16(object + 0x54u, 0x28u);
        set_sub(object, 4u);
        break;
    }
    case 4u:
        if (!counted(object + 0x54u)) return;
        sor1_w8(object + 0x0Au, 2u);
        set_sub(object, 5u);
        sor1_w16(object + 0x54u, 0x28u);
        break;
    case 5u:
        if (!counted(object + 0x54u)) return;
        sor1_w16(object + 0x58u, 2u);
        sor1_tile_animation(object, HIT_TILE, 0x10u);
        sor1_aim_turn(object);
        sor1_w16(object + 0x54u, 0x1Eu);
        set_sub(object, 6u);
        sor1_sound_queue(0xDAu);
        break;
    case 6u:
        if (!counted(object + 0x54u)) return;
        sor1_tile_animation(object, HIT_TILE, 0x18u);
        sor1_aim_turn(object);
        sor1_w8(object + 0x0Au, 1u);
        sor1_w16(object + 0x54u, 0x3Cu);
        set_sub(object, 7u);
        sor1_shake_start();
        break;
    case 7u:
        if (!counted(object + 0x54u)) {
            const uint16_t step = sor1_r16(object + 0x58u);
            sor1_w16(object + 0x18u, (uint16_t)(sor1_r16(object + 0x18u) + step));
            sor1_w16(object + 0x58u, (uint16_t)(0u - step));
            return;
        }
        (void)on_ground(object);
        sor1_w16(object + 0x54u, 0x3Cu);
        set_sub(object, 8u);
        sor1_score_add_entry(held(object) == 0xB800u ? 0xFFFF0Cu : 0xFFFF14u, 0x0Bu);
        break;
    default:
        if (!counted(object + 0x54u)) return;
        sor1_w16(0xFFFB0Cu, 0x40u);
        sor1_w8(0xFFFA71u, 1u);
        sor1_w8(0xFFFA79u, 1u);
        break;
    }
}

/* @routine $00B378
 * A jump to $01306A: the last boss when he fights (states 0 to $E, their steps in +$5B). He stops
 * while no player is in the game. $FFFA53 throws him down once, unless he falls, is held or
 * has no strength left. */
void sor1_boss_fight(uint32_t object) {
    if (sor1_r8(0xFFB800u) != 1u && sor1_r8(0xFFB880u) != 1u) {
        frames_stop(object);
        return;
    }
    const uint8_t down = sor1_r8(0xFFFA53u), before = sor1_r8(object + 0x30u);
    sor1_w8(0xFFFA53u, down & 0xFEu);
    if ((down & 1u) != 0u && (int16_t)sor1_r16(object + 0x32u) > 0 && before != 9u && before != 0x0Au) {
        set_state(object, 9u);
        sor1_thrown_away(object);
    }
    switch (sor1_r8(object + 0x30u)) {
    case 0x0u: starts(object); break;
    case 0x1u:
        sor1_aim_dash(object);
        wait_near(object);
        break;
    case 0x2u: strikes(object); break;
    case 0x3u: waits(object); break;
    case 0x4u: crosses(object); break;
    case 0x5u: runs_away(object); break;
    case 0x6u: runs_at(object); break;
    case 0x7u: shoots(object); break;
    case 0x8u: is_hit(object); break;
    case 0x9u: falls(object); break;
    case 0xAu: is_held(object); break;
    case 0xBu: sor1_held_behind(object, HIT_TILE, 0x14u, 0x0Du, 5u); break;
    case 0xCu: is_thrown(object); break;
    case 0xDu: is_thrown_back(object); break;
    case 0xEu: is_beaten(object); break;
    default: break;
    }
}
