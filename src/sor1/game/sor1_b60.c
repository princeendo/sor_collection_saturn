/* Batch 60: how an enemy walks and is stopped, its fall in place, the throw of all
 * the enemies shown, the players' push out of walls, and two cleared planes. */
#include "sor1_game.h"

enum { VDP_CTRL = 0xC00004 };

static void state_7(uint32_t object) { sor1_w16(object + 0x30u, 0x0700u); }

/* Stopped: state 7, or 1 when it is in state 7 already. */
static void state_7_or_1(uint32_t object) {
    sor1_w16(object + 0x30u, sor1_r8(object + 0x30u) == 7u ? 0x0100u : 0x0700u);
}

/* `distance` in the direction of the speed (a long) at `speed`; 0 when it is still. */
static uint16_t ahead(uint32_t speed, uint16_t distance) {
    const int32_t v = (int32_t)sor1_r32(speed);
    return v > 0 ? distance : v < 0 ? (uint16_t)-distance : 0u;
}

/* The same, but `distance` when it is still. */
static uint16_t ahead_or_right(uint32_t speed, uint16_t distance) {
    return (sor1_r8(speed) & 0x80u) != 0u ? (uint16_t)-distance : distance;
}

/* Ground of kind 2 moves an object a pixel to the right, kind 3 to the left. */
static void carried(uint32_t object, uint8_t kind) {
    if (kind == 2u) sor1_w16(object + 0x10u, (uint16_t)(sor1_r16(object + 0x10u) + 1u));
    if (kind == 3u) sor1_w16(object + 0x10u, (uint16_t)(sor1_r16(object + 0x10u) - 1u));
}

/* Whether stage 7's ground stops an object: more than $F0 high 48 pixels to the right,
 * unless it goes to the back and not to the right; or, while it goes left and to the back, at height 0
 * 10 pixels to the left and 4 to the back. */
static bool stopped_stage_7(uint32_t object) {
    const int32_t x = (int32_t)sor1_r32(object + 0x1Cu), z = (int32_t)sor1_r32(object + 0x20u);
    uint16_t height;
    if (x > 0 || z >= 0) {
        (void)sor1_ground_x(object, 0x30u, &height);
        if ((int16_t)height > 0xF0) return true;
    }
    if (x >= 0 || z >= 0) return false;
    (void)sor1_ground(object, 0xFFF6u, 0xFFFCu, 0u, &height);
    return height == 0u;
}

/* @routine $009E68
 * A step of a walking enemy in X and depth; in the air it falls as well. True when it has
 * landed or was stopped: the ground ahead or a solid object (state 7), a place at height 0
 * or stage 7's ground (state 7, or 1 from 7). Callers read only that. */
bool sor1_enemy_walk(uint32_t object) {
    uint16_t height;
    uint8_t kind = sor1_ground_here(object, &height);
    if (kind == 0u) {
        (void)sor1_step_x(object);
        (void)sor1_step_depth(object);
        return sor1_fall(object, &kind);
    }
    carried(object, kind);
    if (sor1_r16(0xFFFF02u) == 6u) {
        if (stopped_stage_7(object)) {
            state_7_or_1(object);
            return true;
        }
    } else {
        if (sor1_ground(object, ahead(object + 0x1Cu, 10u), ahead(object + 0x20u, 4u), 0u, &height) == 0u) {
            state_7(object);
            return true;
        }
        if (height == 0u) {
            state_7_or_1(object);
            return true;
        }
    }
    (void)sor1_step_x(object);
    (void)sor1_step_depth(object);
    uint32_t solid;
    if (!sor1_solid_find(object, &solid)) return false;
    state_7(object);
    return true;
}

/* @routine $009F22
 * sor1_step_x_ground(), but in stage 7, at height $60 or more, a step only on ground above
 * $F0, or toward ground 32 pixels ahead that is not at 0 and below $F0. */
void sor1_step_x_stage(uint32_t object) {
    if (sor1_r16(0xFFFF02u) != 6u || sor1_r16(object + 0x18u) < 0x60u) {
        sor1_step_x_ground(object);
        return;
    }
    uint16_t height;
    (void)sor1_ground_here(object, &height);
    if ((int16_t)height <= 0xF0) {
        (void)sor1_ground_x(object, ahead_or_right(object + 0x1Cu, 0x20u), &height);
        if (height == 0u || (int16_t)height >= 0xF0) return;
    }
    (void)sor1_step_x(object);
}

/* @routine $0092D0
 * An enemy that does not walk: it falls in the air, and moves with the ground. True when it
 * is on the ground. */
bool sor1_enemy_rest(uint32_t object) {
    uint16_t height;
    uint8_t kind = sor1_ground_here(object, &height);
    if (kind == 0u) return sor1_fall(object, &kind);
    carried(object, kind);
    return true;
}

/* @routine $0092C8
 * Move an object with the ground it is on. */
void sor1_ground_carry(uint32_t object) {
    uint16_t height;
    carried(object, sor1_ground_here(object, &height));
}

/* @routine $009F6A
 * A step in X only, on the ground: state 7 when 10 pixels ahead it is at height 0 or above
 * $F0; a solid object stops it too (state 7, or 1 from 7). In the air it falls instead.
 * True when the step met the street's end (bit 0 of D5, which callers read). */
bool sor1_enemy_walk_x(uint32_t object) {
    uint16_t height;
    uint8_t kind = sor1_ground_here(object, &height);
    if (kind == 0u) {
        (void)sor1_fall(object, &kind);
        return false;
    }
    (void)sor1_ground_x(object, ahead_or_right(object + 0x1Cu, 10u), &height);
    if (height == 0u || (int16_t)height > 0xF0) {
        state_7(object);
        return false;
    }
    const bool end = sor1_step_x(object);
    uint32_t solid;
    if (sor1_solid_find(object, &solid)) state_7_or_1(object);
    return end;
}

/* @routine $009FE6
 * The same in depth only, by the ground 8 ahead (above $100); it does not fall. True at the
 * street's edge (bit 1 of D5). */
bool sor1_enemy_walk_depth(uint32_t object) {
    uint16_t height;
    (void)sor1_ground_z(object, ahead_or_right(object + 0x20u, 8u), &height);
    if (height == 0u || (int16_t)height > 0x100) {
        state_7(object);
        return false;
    }
    const bool end = sor1_step_depth(object);
    uint32_t solid;
    if (sor1_solid_find(object, &solid)) state_7_or_1(object);
    return end;
}

/* @routine $0097FE
 * Send an object at `speed` (D6) to its target. */
void sor1_go_to_target(uint32_t object, uint16_t speed) { sor1_go_by_target(object, 0u, speed); }

/* @routine $009494
 * Throw every enemy that shows (as in sor1_enemies_beat()) and that no player holds (+$4C)
 * up in state 3 (bit 0 of +$31 set): 4 pixels a frame to the right, or to the left from stage 7 on. Its
 * strength stays. 3 in $FFFA53. */
void sor1_enemies_throw(void) {
    sor1_w8(0xFFFA53u, 3u);
    const uint16_t held = sor1_r16(0xFFB84Cu), held_2 = sor1_r16(0xFFB8CCu);
    const bool left = sor1_r16(0xFFFF02u) >= 6u;
    for (uint32_t enemy = 0xFFB900u; enemy < 0xFFC900u; enemy += 0x80u) {
        const uint8_t type = sor1_r8(enemy);
        if (type == 0u || (sor1_r8(enemy + 1u) & 1u) != 0u || sor1_r16(enemy + 0x0Eu) == 0u) continue;
        if (sor1_not_enemy(type) || (sor1_r8(enemy + 0x48u) & 0x80u) != 0u || sor1_r8(enemy + 0x30u) == 6u) continue;
        if ((enemy & 0xFFFFu) == held || (enemy & 0xFFFFu) == held_2) continue;
        sor1_w16(enemy + 0x30u, 0x0301u);
        sor1_w8(enemy + 0x4Au, 0u);
        sor1_w16(enemy + 0x1Cu, left ? 0xFFFCu : 4u);
        sor1_w16(enemy + 0x24u, 0xFFF9u);
        sor1_w8(enemy + 1u, sor1_r8(enemy + 1u) | 4u);
        sor1_w8(enemy + 0x0Au, 0u);
        sor1_w16(enemy + 8u, left ? 4u : 6u);
    }
}

/* @routine $0051CC
 * sor1_player_push_out() for both players. */
void sor1_players_push_out(void) {
    sor1_player_push_out(0xFFB800u);
    sor1_player_push_out(0xFFB880u);
}

static void vram_4k_clear(uint32_t command) {
    sor1_dev_write(VDP_CTRL, command, 4u);
    for (uint32_t i = 0; i < 32u; i++) sor1_vdp_fill(0u);
}

/* @routine $007F18
 * Clear VRAM $C000-$CFFF. */
void sor1_vram_c000_clear(void) { vram_4k_clear(0x40000003u); }

/* @routine $007F24
 * Clear VRAM $E000-$EFFF. */
void sor1_vram_e000_clear(void) { vram_4k_clear(0x60000003u); }
