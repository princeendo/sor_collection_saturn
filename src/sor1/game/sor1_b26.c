/* Batch 26: the panel's tiles, the players' push out of walls, the end of a stage's
 * enemies, their ways to a target, hits on an object, falls and steps. */
#include "sor1_game.h"

enum { VDP_CTRL = 0xC00004 };

/* @routine $010F80
 * Send what has changed in the panel, in the modes ($FFFF00) $14-$1A, $28 and $2A: its map,
 * a cleared area (bit 0 of $FFFA7A), the window's height (register $12) and the tiles of
 * the bars waiting at $FFFC0C, $FFFC10, $FFF502 and $FFF508. */
void sor1_panel_send(void) {
    const uint16_t mode = sor1_r16(0xFFFF00u);
    if (mode != 0x28u && mode != 0x2Au && (mode < 0x14u || mode >= 0x1Cu)) return;
    sor1_tilemaps(3u);
    const uint8_t clear = sor1_r8(0xFFFA7Au);
    sor1_w8(0xFFFA7Au, clear & 0xFEu);
    if ((clear & 1u) != 0u) {
        sor1_dev_write(VDP_CTRL, 0x52400003u, 4u);
        for (uint32_t i = 0; i < 11u; i++) sor1_vdp_fill(0u);
    }
    const bool plain = sor1_r8(0xFFDE00u) == 0u;
    if (plain) sor1_dev_write(VDP_CTRL, 0x9204u, 2u);
    if (mode != 0x18u && mode != 0x1Au) {
        if (sor1_r8(0xFFFA77u) != 0u) sor1_dev_write(VDP_CTRL, 0x9205u, 2u);
        if (sor1_r8(0xFFF500u) != 0u) {
            if (plain) sor1_dev_write(VDP_CTRL, 0x9205u, 2u);
            sor1_tilemaps(9u);
        }
    }
    for (uint32_t i = 0; i < 2u; i++) {
        const uint32_t slot = 0xFFFC0Cu + i * 4u, source = sor1_r32(slot);
        if (source == 0u) continue;
        sor1_dev_write(VDP_CTRL, 0x5B400003u + (i << 21), 4u);
        sor1_bar_tile(slot, source);
        if (i == 1u) return; /* the bosses' bars wait a frame */
    }
    for (uint32_t i = 0; i < 2u; i++) {
        const uint32_t slot = 0xFFF502u + i * 6u;
        if (sor1_r16(slot) == 0u) continue;
        sor1_dev_write(VDP_CTRL, 0x5F800003u + (i << 21), 4u);
        sor1_bar_tile_from(slot + 2u);
    }
}

/* @routine $0051D6
 * Move a player in play whose ground is at height 0 out of it: to the nearest place left
 * or right, by steps of 8 pixels, where the ground is not at height 0. Stage 7 starts from 24 to the
 * left. The original never ends when there is none. */
void sor1_player_push_out(uint32_t player) {
    if (sor1_r8(player) != 1u) return;
    uint16_t height;
    (void)sor1_ground_here(player, &height);
    if (height != 0u) return;
    uint16_t step = sor1_r16(0xFFFF02u) == 6u ? 0xFFE8u : 8u;
    for (;; step = (uint16_t)(step + 8u)) {
        (void)sor1_ground_x(player, step, &height);
        if (height != 0u) break;
        (void)sor1_ground_x(player, (uint16_t)-step, &height);
        if (height != 0u) {
            step = (uint16_t)-step;
            break;
        }
    }
    sor1_w16(player + 0x10u, (uint16_t)(sor1_r16(player + 0x10u) + step));
}

/* @routine $009566
 * Keep the camera's X at $FFFB44, put every enemy that has its animations (+4) and bit 0 of
 * +1 clear in state 4 without strength (+$4A from its X), and make an object of type $29 in
 * the first free one of the 24 from $FFC900, or over the first when none is. */
void sor1_enemies_end(void) {
    sor1_w16(0xFFFB44u, sor1_r16(0xFFE002u));
    for (uint32_t enemy = 0xFFB900u; enemy < 0xFFC900u; enemy += 0x80u) {
        const uint8_t type = sor1_r8(enemy);
        if (type == 0u || (sor1_r8(enemy + 1u) & 1u) != 0u || sor1_r32(enemy + 4u) == 0u) continue;
        if (sor1_not_enemy(type)) continue;
        sor1_w16(enemy + 0x30u, 0x0400u);
        sor1_w16(enemy + 0x32u, 0xFFFFu);
        sor1_w8(enemy + 0x4Au, sor1_r8(enemy + 0x11u) & 3u);
    }
    for (uint32_t object = 0xFFC900u; object < 0xFFD500u; object += 0x80u) {
        if (sor1_r8(object) != 0u) continue;
        sor1_w8(object, 0x29u);
        return;
    }
    sor1_w16(0xFFC900u, 0x2900u);
}

static uint16_t apart(uint16_t a, uint16_t b) {
    const uint16_t d = (uint16_t)(a - b);
    return (d & 0x8000u) != 0u ? (uint16_t)-d : d;
}

/* @routine $009604
 * Send an enemy to its place (+$60, +$62) at the speed +$64. True, and the speeds not
 * changed, when it is less than 4 pixels away in both. */
bool sor1_go_to_place(uint32_t enemy) {
    const uint16_t to_x = sor1_r16(enemy + 0x60u), to_z = sor1_r16(enemy + 0x62u);
    const uint16_t x = sor1_r16(enemy + 0x10u), z = sor1_r16(enemy + 0x14u);
    if (apart(to_x, x) < 4u && apart(to_z, z) < 4u) return true;
    uint32_t speed_x, speed_z;
    sor1_speed_to(to_x, to_z, x, z, sor1_r16(enemy + 0x64u), &speed_x, &speed_z);
    sor1_w32(enemy + 0x1Cu, speed_x);
    sor1_w32(enemy + 0x20u, speed_z);
    return false;
}

/* @routine $009648
 * Choose where an enemy goes (+$60, +$62): `side` pixels from its target (+$42) on its own
 * side, at the target's depth. */
void sor1_place_beside(uint32_t enemy, uint16_t side) {
    const uint32_t target = sor1_r16(enemy + 0x42u);
    const uint16_t at = sor1_r16(target + 0x10u);
    sor1_w16(enemy + 0x62u, sor1_r16(target + 0x14u));
    sor1_w16(enemy + 0x60u, (uint16_t)((int16_t)at < (int16_t)sor1_r16(enemy + 0x10u) ? at + side : at - side));
}

/* @routine $00AAA0
 * How an object and a player touch: 1, the object's blow (box +2) meets the player's body;
 * 2, the player's blow meets the object's body (box +3) with +$34 set (the player's +$42
 * then takes the place of bit 0 of the object's +$37); 3, the same without +$34, at nearly the same
 * height; 0, no hit. The original also leaves 2 in D6, or 0 when the object is left of the
 * player: callers of $00AA22 read it, and can compare the two again. */
uint8_t sor1_player_touch(uint32_t object, uint32_t player) {
    const uint8_t body = sor1_r8(object + 3u), blow = sor1_r8(object + 2u);
    if (sor1_r16(player + 0x64u) != 0u && body != 0u && sor1_box_meets(object, player + 0x66u, body)) {
        if (sor1_r8(player + 0x34u) != 0u) {
            const uint16_t x = sor1_r16(object + 0x28u);
            if (x < 0x78u || x >= 0x1C8u) return 0u;
            sor1_w8(object + 0x37u, (uint8_t)((sor1_r8(object + 0x37u) & 0xFEu) | sor1_r8(player + 0x42u)));
            return 2u;
        }
        if (sor1_r16(player + 0x4Cu) != 0u || sor1_r8(player + 0x7Cu) == 3u) return 0u;
        sor1_left_d2 = apart(sor1_r16(player + 0x18u), sor1_r16(object + 0x18u));
        return (int16_t)sor1_left_d2 > 8 ? 0u : 3u;
    }
    if (blow == 0u || sor1_r16(player + 0x70u) == 0u || !sor1_box_meets(object, player + 0x72u, blow)) return 0u;
    return (sor1_r8(player + 0x7Cu) & 1u) != 0u ? 0u : 1u;
}

/* @routine $00AD04
 * Whether box `box` of an object meets the body of its target (+$42). */
bool sor1_target_meets(uint32_t object, uint16_t box) {
    const uint32_t body = sor1_r16(object + 0x42u) + 0x70u;
    return sor1_r16(body) != 0u && sor1_box_meets(object, body + 2u, box);
}

/* @routine $00969E
 * As sor1_animation_face(), but to the one behind the object at +$3E: a player itself, the
 * +$3E of one of the 32 from $FFB900, and the +$52, if set, of one from $FFC900. */
bool sor1_animation_face_from(uint32_t object, uint16_t offset) {
    uint32_t from = sor1_r16(object + 0x3Eu);
    if (from >= 0xC900u) {
        const uint16_t owner = sor1_r16(from + 0x52u);
        if (owner != 0u) from = owner;
    } else if (from >= 0xB900u) {
        from = sor1_r16(from + 0x3Eu);
    }
    const bool left = (int16_t)sor1_r16(from + 0x10u) <= (int16_t)sor1_r16(object + 0x10u);
    offset = left ? offset | 2u : (uint16_t)(offset & ~2u);
    sor1_animation_start(object, sor1_r32(object + 4u), offset);
    return left;
}

/* @routine $00973E
 * Let an enemy fall ($1.2 more speed a call, to $10). True when it lands, with the kind of
 * ground in `*kind` ($0092D4 reads it). Below height $FC, or on ground at height
 * 0, it is lost: a cry, off the list of five and state 6 (but for type $28). */
bool sor1_fall(uint32_t object, uint8_t *kind) {
    uint32_t speed = sor1_r32(object + 0x24u) + 0x00012000u;
    if ((speed & 0x00800000u) == 0u && speed >= 0x00100000u) speed = 0x00100000u;
    sor1_w32(object + 0x24u, speed);
    sor1_w32(object + 0x18u, sor1_r32(object + 0x18u) + speed);
    uint16_t height;
    *kind = sor1_ground_here(object, &height);
    const uint16_t at = sor1_r16(object + 0x18u);
    if (*kind == 0u) {
        if ((int16_t)height >= 0x100) sor1_w8(object + 1u, sor1_r8(object + 1u) | 0x10u);
        if ((int16_t)at < 0xFC) return false;
    } else if ((int16_t)at <= 0xFC) {
        /* Animation 4 does not land from $E or more under the ground. */
        if ((sor1_r16(object + 8u) & 0xFFFDu) != 4u || (uint16_t)(at - height) < 0x0Eu) {
            sor1_w16(object + 0x18u, height);
            if (height != 0u) return true;
        } else if (height != 0u) {
            return false;
        }
    }
    if (sor1_r8(object) != 0x28u) {
        sor1_enemy_cry(object);
        sor1_list_leave(object);
        sor1_w16(object + 0x30u, 0x0600u);
    }
    return false;
}

/* @routine $009F56
 * sor1_step_x(), unless the ground 12 pixels ahead is at height 0. */
void sor1_step_x_ground(uint32_t object) {
    uint16_t height;
    (void)sor1_ground_x(object, (sor1_r8(object + 0x1Cu) & 0x80u) != 0u ? 0xFFF4u : 12u, &height);
    if (height != 0u) (void)sor1_step_x(object);
}

/* @routine $009E26
 * Add an enemy's worth (the entry in +$39) to the score: player 2's when bit 7 is set. */
void sor1_enemy_score(uint32_t enemy) {
    const uint8_t entry = sor1_r8(enemy + 0x39u);
    sor1_score_add_entry((entry & 0x80u) != 0u ? 0xFFFF14u : 0xFFFF0Cu, entry & 0x7Fu);
}
