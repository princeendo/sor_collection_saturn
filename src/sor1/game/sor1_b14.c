/* Batch 14: a stage's palette and the bosses (types from $55): their targets, strength,
 * distances and speeds. */
#include "sor1_game.h"

/* @routine $00354E
 * Take +$34 of the object +$4C names into a player's +$56, once while bit 2 of +$4B is
 * clear. With +$56 zero all other bits of +$4B are cleared first. */
void sor1_take_34(uint32_t player) {
    if (sor1_r8(player + 0x56u) == 0u) sor1_w8(player + 0x4Bu, sor1_r8(player + 0x4Bu) & 4u);
    if ((sor1_r8(player + 0x4Bu) & 4u) != 0u) return;
    const uint16_t other = sor1_r16(player + 0x4Cu);
    if (other == 0u) return;
    const uint8_t value = sor1_r8(other + 0x34u);
    if (value == 0u) return;
    sor1_w8(player + 0x56u, value);
    sor1_w8(player + 0x4Bu, sor1_r8(player + 0x4Bu) | 4u);
}

/* @routine $002A10
 * Gravity, as a player's state. */
void sor1_state_gravity_2a10(uint32_t player) { sor1_gravity(player); }

/* @routine $000576
 * Load the stage's palette, from the table at $01C378. Returns the address after the
 * pointer there (A3): the byte that names the stage's list of patterns. */
uint32_t sor1_stage_palette(void) {
    const uint32_t entry = 0x01C378u + sor1_r16(0xFFFF02u) * 6u;
    sor1_palette_load(sor1_be32(sor1_data(entry, 4u)));
    sor1_w8(0xFFFA6Au, 0x0Fu);
    return entry + 4u;
}

static uint16_t apart(uint16_t a, uint16_t b) {
    const uint16_t d = (uint16_t)(a - b);
    return (d & 0x8000u) != 0u ? (uint16_t)-d : d;
}

/* @routine $016D40
 * The player a boss goes for (A1): the one it has (+$64) while +$66 is set, the only one,
 * or the nearer; but with +$5D set, one within $78 pixels sends it after the other (player
 * 2 is looked at first for 1, player 1 above). */
uint32_t sor1_boss_target(uint32_t boss) {
    const uint32_t one = 0xFFB800u, two = 0xFFB880u;
    if (sor1_r8(boss + 0x66u) != 0u) return 0xFF0000u | sor1_r16(boss + 0x64u);
    const uint8_t playing = sor1_r8(0xFFFF18u), way = sor1_r8(boss + 0x5Du);
    if (playing < 2u) return one;
    if (playing == 2u) return two;
    const uint16_t x = sor1_r16(boss + 0x10u);
    const uint16_t to_one = apart(sor1_r16(one + 0x10u), x), to_two = apart(x, sor1_r16(two + 0x10u));
    if (way == 1u) {
        if (to_two < 0x78u) return one;
        if (to_one < 0x78u) return two;
    } else if (way > 1u) {
        if (to_one < 0x78u) return two;
        if (to_two < 0x78u) return one;
    }
    return to_two < to_one ? two : one;
}

/* @routine $017EDC
 * A boss's +$4A and strength (+$32), by its type (from $55) and the difficulty; more with
 * bit 6 of $FFFA05 clear. */
void sor1_boss_strength(uint32_t boss) {
    const uint8_t *entry = sor1_data(0x017F26u + (uint8_t)(sor1_r8(boss) - 0x55u), 5u);
    uint8_t value = entry[0];
    uint16_t strength = entry[4];
    const uint16_t difficulty = sor1_r16(0xFFFFC6u);
    if (difficulty == 0u) value >>= 1;
    if (difficulty >= 2u) value = (uint8_t)(value * 2u);
    if (difficulty > 2u) strength += 5u;
    if ((sor1_r8(0xFFFA05u) & 0x40u) == 0u) {
        if (sor1_r16(0xFFFF02u) == 7u) strength += 2u;
        value = (uint8_t)(value + 2u);
    }
    sor1_w8(boss + 0x4Au, value);
    sor1_w16(boss + 0x32u, strength);
    sor1_left_d2 = strength;
}

/* @routine $017F2E
 * Enter a boss. With +$40 set but for bit 7, it and another of its type among the 32
 * objects from $FFB900 name each other (+$5E; +$5D is 1 and, for this one, 2). Then, with
 * bit 6 of $FFFA05 set, its address goes to $FFF502, or for one of two to $FFF508, and its
 * +$41 to $FFF50F, unless a lone boss finds one more than it there. */
void sor1_boss_enter(uint32_t boss) {
    const uint8_t two = sor1_r8(boss + 0x40u) & 0x7Fu;
    sor1_w8(boss + 0x40u, two);
    if (two != 0u) {
        for (uint32_t i = 0, other = 0xFFB900u; i < 32u; i++, other += 0x80u) {
            if (sor1_r8(other) != sor1_r8(boss) || (other & 0xFFFFu) == (boss & 0xFFFFu)) continue;
            sor1_w8(boss + 0x5Du, 2u);
            sor1_w16(boss + 0x5Eu, (uint16_t)other);
            sor1_w8(other + 0x5Du, 1u);
            sor1_w16(other + 0x5Eu, (uint16_t)boss);
            break;
        }
    }
    if ((sor1_r8(0xFFFA05u) & 0x40u) == 0u) return;
    const uint8_t number = sor1_r8(boss + 0x41u);
    if (two != 0u || (uint8_t)(number + 1u) != sor1_r8(0xFFF50Fu)) sor1_w8(0xFFF50Fu, number);
    if (two == 0u) {
        sor1_w16(0xFFF502u, (uint16_t)boss);
    } else {
        sor1_w16(0xFFF508u, (uint16_t)boss);
        sor1_w8(boss + 0x40u, 0u);
    }
}

/* @routine $01108E
 * sor1_bar_tile_plain() of the value at `source`. */
void sor1_bar_tile_from(uint32_t source) { sor1_bar_tile_plain(sor1_be32(sor1_data(source, 4u))); }

/* @routine $01724C
 * Give an object (A1) the table `animations` (D2; +4) and start its animation `offset`. */
void sor1_animations_set(uint32_t object, uint32_t animations, uint16_t offset) {
    sor1_w32(object + 4u, animations);
    sor1_animation_start(object, animations, offset);
}

/* @routine $0179F8
 * Set a boss's +$77 when its target cannot be hit: bit 1 of the target's +$59 or +$4B, or
 * its state +$30 in $5A-$5F. */
void sor1_boss_target_safe(uint32_t boss, uint32_t target) {
    const uint8_t state = sor1_r8(target + 0x30u);
    const bool safe = ((sor1_r8(target + 0x59u) | sor1_r8(target + 0x4Bu)) & 2u) != 0u || (state >= 0x5Au && state <= 0x5Fu);
    sor1_w8(boss + 0x77u, safe ? 1u : 0u);
}

/* @routine $017AB8
 * Move a boss by its speeds, in depth 0 to $70 and in height to no more than +$4C. */
void sor1_boss_move(uint32_t boss) {
    sor1_w32(boss + 0x10u, sor1_r32(boss + 0x10u) + sor1_r32(boss + 0x1Cu));
    uint32_t to = sor1_r32(boss + 0x14u) + sor1_r32(boss + 0x20u);
    if ((to & 0x80000000u) != 0u) to = 0u;
    if (to > 0x00700000u) to = 0x00700000u;
    sor1_w32(boss + 0x14u, to);
    const uint32_t ground = sor1_r32(boss + 0x4Cu);
    to = sor1_r32(boss + 0x18u) + sor1_r32(boss + 0x24u);
    sor1_w32(boss + 0x18u, to > ground ? ground : to);
}

/* How far `target` is from `boss` along the axis at `axis`, and in `*before` $FF when it
 * is to the left or behind. */
static uint16_t distance(uint32_t boss, uint32_t target, uint32_t axis, uint8_t *before) {
    const uint16_t d = (uint16_t)(sor1_r16(target + axis) - sor1_r16(boss + axis));
    *before = (d & 0x8000u) != 0u ? 0xFFu : 0u;
    return *before != 0u ? (uint16_t)-d : d;
}

/* @routine $017B2C
 * A boss's distance in depth from its target (+$52), and its side (+$61). */
void sor1_boss_depth_to(uint32_t boss, uint32_t target) {
    uint8_t before;
    sor1_w16(boss + 0x52u, distance(boss, target, 0x14u, &before));
    sor1_w8(boss + 0x61u, before);
}

/* @routine $015898
 * Start a boss's animation (+8) again, from its type's table at $0158B4. */
void sor1_boss_animation(uint32_t boss) {
    const uint32_t table = 0x0158B4u + (uint32_t)(int32_t)((sor1_r8(boss) - 0x55) * 4);
    sor1_animation_start(boss, sor1_be32(sor1_data(table, 4u)), sor1_r16(boss + 8u));
}

/* @routine $017B42
 * sor1_stop() again, for the bosses. */
void sor1_boss_stop(uint32_t boss) { sor1_stop(boss); }

/* @routine $017E3A
 * How far a boss stands from its target, by its type, from the signed bytes at `table`, in
 * 65536ths of a pixel (D1). The original also leaves the target's X (long) in D0. */
uint32_t sor1_boss_beside(uint32_t boss, uint32_t table) {
    return (uint32_t)(int32_t)(int8_t)sor1_data(table + (uint8_t)(sor1_r8(boss) - 0x55u), 1u)[0] << 16;
}

/* @routine $017A94
 * A boss's distance in X from its target (+$50), and its side (+$60). */
void sor1_boss_x_to(uint32_t boss, uint32_t target) {
    uint8_t before;
    sor1_w16(boss + 0x50u, distance(boss, target, 0x10u, &before));
    sor1_w8(boss + 0x60u, before);
}

/* @routine $0179AC
 * The speed in depth (+$20) that keeps a boss 18 to 21 pixels behind its target, by their
 * distance (+$52). */
void sor1_boss_depth_keep(uint32_t boss) {
    const uint16_t apart_by = sor1_r16(boss + 0x52u);
    int32_t speed;
    if (sor1_r8(boss + 0x61u) != 0u || apart_by < 8u) speed = -4;
    else if (apart_by >= 0x20u) speed = 4;
    else if (apart_by >= 0x1Au) speed = 2;
    else if (apart_by >= 0x16u) speed = 1;
    else speed = apart_by >= 0x12u ? 0 : -1;
    sor1_w32(boss + 0x20u, (uint32_t)speed << 16);
}

/* @routine $0171F8
 * Clear the 128 bytes of an object. */
void sor1_object_clear(uint32_t object) {
    for (uint32_t i = 0; i < 0x80u; i += 4u) sor1_w32(object + i, 0u);
}

/* @routine $01797E
 * The speed in depth (+$20) that takes a boss to its target's, by their distance (+$52). */
void sor1_boss_depth_close(uint32_t boss) {
    const uint16_t apart_by = sor1_r16(boss + 0x52u);
    const int32_t speed = apart_by >= 0x20u ? 4 : apart_by >= 0x10u ? 2 : apart_by >= 8u ? 1 : 0;
    sor1_w32(boss + 0x20u, (uint32_t)(sor1_r8(boss + 0x61u) != 0u ? -speed : speed) << 16);
}

/* @routine $017A6E
 * Walk a boss to and fro in depth, a pixel a frame: 32 frames each way, counted at +$6B.
 * The original compares the count as a word whose high byte is what its caller left in D7;
 * `above` is that word, and with a high byte the count starts again each frame. */
void sor1_boss_sway(uint32_t boss, uint16_t above) {
    uint8_t count = (uint8_t)(sor1_r8(boss + 0x6Bu) + 1u);
    const uint16_t frames = (uint16_t)((above & 0xFF00u) | count);
    if (frames >= 0x40u) count = 0u;
    sor1_w8(boss + 0x6Bu, count);
    sor1_w32(boss + 0x20u, frames >= 0x20u && frames < 0x40u ? 0xFFFF0000u : 0x00010000u);
}
