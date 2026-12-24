/* Batch 13: an enemy held or gone, distances, a wall of objects, small steps of the
 * players, of dropped objects and of the list of five. */
#include "sor1_game.h"

/* @routine $00A0C2
 * Put an object -`ahead` pixels in front of the one that holds it (+$3E), at the same depth
 * and height, in frame `frame` of animation `offset`, two more when the holder faces
 * right. `way` (+$4B) 2 or 6 turns the animation round. */
void sor1_hold_place(uint32_t object, uint16_t offset, uint8_t way, uint8_t frame, uint16_t ahead) {
    const uint32_t holder = sor1_r16(object + 0x3Eu);
    sor1_w8(object + 0x4Bu, way);
    sor1_w8(object + 1u, sor1_r8(object + 1u) & 0xFBu);
    if ((sor1_r8(holder + 9u) & 2u) == 0u) {
        ahead = (uint16_t)-ahead;
        offset = (uint16_t)((offset & 0xFF00u) | ((offset + 2u) & 0xFFu));
    }
    if (way == 2u || way == 6u) offset ^= 2u;
    sor1_w16(object + 0x10u, (uint16_t)(sor1_r16(holder + 0x10u) + ahead));
    sor1_w16(object + 0x14u, sor1_r16(holder + 0x14u));
    sor1_w16(object + 0x18u, sor1_r16(holder + 0x18u));
    sor1_w16(object + 8u, offset);
    sor1_w8(object + 0x0Au, frame);
    sor1_w8(object + 0x50u, 0u);
}

/* @routine $00AD1E
 * sor1_ground() at `dz` in depth. */
uint8_t sor1_ground_z(uint32_t object, uint16_t dz, uint16_t *height) { return sor1_ground(object, 0u, dz, 0u, height); }

/* @routine $0097CE
 * Whether an object's X on the screen (+$28) is $80-$1BF, the picture's width. */
bool sor1_on_screen(uint32_t object) {
    const uint16_t x = sor1_r16(object + 0x28u);
    return x >= 0x80u && x < 0x1C0u;
}

static uint32_t apart(uint32_t a, uint32_t b) {
    const uint32_t d = a - b;
    return (d & 0x80000000u) != 0u ? 0u - d : d;
}

/* @routine $0098E8
 * About how far an object is from its target (+$42) on the ground, in 65536ths: the
 * longer side and three eighths of the shorter. */
uint32_t sor1_target_distance(uint32_t object) {
    const uint32_t target = sor1_r16(object + 0x42u);
    const uint32_t across = apart(sor1_r32(target + 0x10u), sor1_r32(object + 0x10u));
    const uint32_t down = apart(sor1_r32(target + 0x14u), sor1_r32(object + 0x14u));
    return down >= across ? (across * 3u >> 3) + down : (down * 3u >> 3) + across;
}

/* @routine $0027CE
 * Whether one of the 68 objects from $FFB900 with bit 0 of +$3A is just in front of a
 * player: within 32 pixels in X and 22 in depth, on the side the player faces. */
bool sor1_blocked_ahead(uint32_t player) {
    const uint16_t x = sor1_r16(player + 0x10u), z = sor1_r16(player + 0x14u);
    const bool left = (sor1_r8(player + 0x30u) & 1u) != 0u;
    for (uint32_t i = 0, object = 0xFFB900u; i < 68u; i++, object += 0x80u) {
        if ((sor1_r8(object + 0x3Au) & 1u) == 0u) continue;
        const uint16_t at = sor1_r16(object + 0x10u), depth = sor1_r16(object + 0x14u);
        if (left != (x >= at)) continue;
        if ((int16_t)(uint16_t)(at - 0x18u) > (int16_t)(uint16_t)(x + 8u)) continue;
        if ((int16_t)(uint16_t)(at + 0x18u) < (int16_t)(uint16_t)(x - 8u)) continue;
        if ((int16_t)(uint16_t)(depth - 0x0Au) > (int16_t)(uint16_t)(z + 0x0Cu)) continue;
        if ((int16_t)(uint16_t)(depth + 0x0Au) < (int16_t)(uint16_t)(z - 0x0Cu)) continue;
        return true;
    }
    return false;
}

/* @routine $0035E2
 * A player's sound, by who it is, when an animation comes to frame 1 (character 2: 3);
 * +$47 is the frame before. */
void sor1_player_frame_sound(uint32_t player) {
    const uint8_t frame = sor1_r8(player + 0x0Au), who = sor1_r8(player + 0x50u);
    if (frame != (who == 2u ? 3u : 1u) || frame == sor1_r8(player + 0x47u)) return;
    sor1_sound_queue(sor1_data(0x003610u + who, 1u)[0]);
}

/* @routine $009350
 * Whether an object of `type` is none of the types from $20 that the table at $00936E has
 * a 0 for. */
bool sor1_not_enemy(uint8_t type) {
    const uint8_t kind = (uint8_t)(type - 0x20u);
    return kind >= 0x0Bu || sor1_data(0x00936Eu + kind, 1u)[0] != 0u;
}

/* @routine $003504
 * If +$60 is set, clear it and +$5E, and put 2 in +$51 of the object +$5E named. */
void sor1_let_go(uint32_t player) {
    if (sor1_r8(player + 0x60u) == 0u) return;
    sor1_w8(player + 0x60u, 0u);
    sor1_w8(sor1_r16(player + 0x5Eu) + 0x51u, 2u);
    sor1_w16(player + 0x5Eu, 0u);
}

/* @routine $00357C
 * Clear a player's +$4C and +$40. */
void sor1_clear_4c(uint32_t player) {
    sor1_w16(player + 0x4Cu, 0u);
    sor1_w8(player + 0x40u, 0u);
}

/* @routine $00DA6C
 * Whether an object is behind its target (+$42), by the side that one faces. */
bool sor1_behind_target(uint32_t object) {
    const uint32_t target = sor1_r16(object + 0x42u);
    const bool right_of = (int16_t)sor1_r16(object + 0x10u) > (int16_t)sor1_r16(target + 0x10u);
    return right_of == ((sor1_r8(target + 9u) & 2u) != 0u);
}

/* @routine $009DC0
 * Count an enemy out: one more at $FFFA70, one less that uses its patterns (counts from
 * $FFFA65 for the numbers from $FFFA60; stage 1 has none in the first place) and one less
 * that uses its colours (from $FFFA6D for $FFFA6A). The original never ends when the
 * third colours, looked for alone if bit 7 is set, are not the enemy's. */
void sor1_enemy_leave(uint32_t enemy) {
    const uint8_t kind = (uint8_t)(sor1_r8(enemy) - 0x20u);
    sor1_w8(0xFFFA70u, sor1_r8(0xFFFA70u) + 1u);
    const uint8_t art = sor1_data(0x000A4Eu + kind, 1u)[0];
    uint32_t i = sor1_r16(0xFFFF02u) == 0u ? 1u : 0u;
    while (i < 2u && sor1_r8(0xFFFA60u + i) != art) i++;
    sor1_w8(0xFFFA65u + i, sor1_r8(0xFFFA65u + i) - 1u);
    const uint8_t colours = (uint8_t)(sor1_data(0x000A5Au + kind, 1u)[0] + sor1_r8(enemy + 0x49u));
    if ((colours & 0x80u) != 0u) i = 2u;
    else if (colours == sor1_r8(0xFFFA6Au)) i = 0u;
    else if (colours == sor1_r8(0xFFFA6Bu)) i = 1u;
    else return;
    sor1_w8(0xFFFA6Du + i, sor1_r8(0xFFFA6Du + i) - 1u);
}

/* @routine $019646
 * Make an object of type $48, if one of the 18 from $FFD100 is free. */
void sor1_make_48(void) {
    uint32_t object;
    if (sor1_free_d100(&object)) sor1_w8(object, 0x48u);
}

/* @routine $006A98
 * sor1_pickup_tile(), with bit 4 of the object's flags (+1) set. */
uint16_t sor1_pickup_tile_4(uint32_t object) {
    sor1_w8(object + 1u, sor1_r8(object + 1u) | 0x10u);
    return sor1_pickup_tile();
}

/* @routine $0067F8
 * Sound $CF, a frame time of 12, bit 0 of +1 cleared, and the next state (+$30). */
void sor1_state_next_cf(uint32_t object) {
    sor1_sound_queue(0xCFu);
    sor1_w8(object + 0x0Du, 0x0Cu);
    sor1_w8(object + 1u, sor1_r8(object + 1u) & 0xFEu);
    sor1_w8(object + 0x30u, sor1_r8(object + 0x30u) + 1u);
}

/* @routine $009328
 * Put object `to` (A1) where `from` (A0) is, to the pixel. */
void sor1_place_copy(uint32_t from, uint32_t to) {
    for (uint32_t i = 0x10u; i <= 0x18u; i += 4u) sor1_w16(to + i, sor1_r16(from + i));
}

/* @routine $002B10
 * Gravity, as a player's state. */
void sor1_state_gravity_2b10(uint32_t player) { sor1_gravity(player); }

/* @routine $006ACA
 * A jump to sor1_sound_queue(). */
void sor1_sound_queue_6aca(uint8_t request) { sor1_sound_queue(request); }

/* @routine $007EEA
 * The first free object of the eight at $FFCD00; false and the address after them when
 * there is none. */
bool sor1_free_cd00(uint32_t *object) {
    for (*object = 0xFFCD00u; *object < 0xFFD100u; *object += 0x80u) {
        if (sor1_r8(*object) == 0u) return true;
    }
    return false;
}

/* @routine $006C52
 * Count +$47 down; at 0 make it 8 and go to state 4. */
void sor1_state_4_after(uint32_t object) {
    const uint8_t left = (uint8_t)(sor1_r8(object + 0x47u) - 1u);
    sor1_w8(object + 0x47u, left != 0u ? left : 8u);
    if (left == 0u) sor1_w8(object + 0x30u, 4u);
}

/* @routine $004D40
 * Sound $A3 with $FFFA44 set to 1 and $FFFA45 to 8, unless $FFFA44 or $FFFA1A is set. */
void sor1_shake_start(void) {
    if (sor1_r16(0xFFFA1Au) != 0u || sor1_r8(0xFFFA44u) != 0u) return;
    sor1_w8(0xFFFA44u, 1u);
    sor1_w8(0xFFFA45u, 8u);
    sor1_sound_queue(0xA3u);
}

/* @routine $0095CE
 * Put an object on the list of five at $FFFB24, counted at $FFFB22, if it has room. */
void sor1_list_join(uint32_t object) {
    for (uint32_t at = 0xFFFB24u; at < 0xFFFB2Eu; at += 2u) {
        if (sor1_r16(at) == 0u) {
            sor1_w16(at, (uint16_t)object);
            sor1_w16(0xFFFB22u, (uint16_t)(sor1_r16(0xFFFB22u) + 1u));
            return;
        }
    }
}

/* @routine $00AC78
 * Whether two spans meet: `a` (D0) and `b` (D1) are places, and each `*_size` two signed
 * bytes, a start and a length. $00AC3C reads on after both pairs, when they meet. */
bool sor1_spans_meet(uint16_t a, uint32_t a_size, uint16_t b, uint32_t b_size) {
    const uint8_t *sa = sor1_data(a_size, 2u), *sb = sor1_data(b_size, 2u);
    const int16_t a_from = (int16_t)(uint16_t)(a + (uint32_t)(int32_t)(int8_t)sa[0]);
    const int16_t a_to = (int16_t)(uint16_t)((uint16_t)a_from + (uint32_t)(int32_t)(int8_t)sa[1]);
    const int16_t b_from = (int16_t)(uint16_t)(b + (uint32_t)(int32_t)(int8_t)sb[0]);
    const int16_t b_to = (int16_t)(uint16_t)((uint16_t)b_from + (uint32_t)(int32_t)(int8_t)sb[1]);
    return b_from <= a_to && b_to >= a_from;
}

/* @routine $00D64C
 * Give an enemy a new object of `type`, from the eight at $FFC900: each names the other
 * (+$52, +$6A). With none free the enemy becomes type $22 in state 1: false. */
bool sor1_enemy_arm(uint32_t enemy, uint8_t type) {
    uint32_t made;
    if (!sor1_free_c900(&made)) {
        sor1_w8(enemy, 0x22u);
        sor1_w8(enemy + 0x40u, 0u);
        sor1_w16(enemy + 0x30u, 0x0100u);
        return false;
    }
    sor1_list_leave(made);
    if (sor1_r16(0xFFFB22u) != 0u) sor1_list_leave(made);
    sor1_w8(made, type);
    sor1_w8(made + 1u, sor1_r8(made + 1u) | 8u);
    sor1_w16(made + 0x52u, (uint16_t)enemy);
    sor1_w16(enemy + 0x6Au, (uint16_t)made);
    sor1_w8(made + 0x51u, 1u);
    sor1_w8(enemy + 0x48u, sor1_r8(enemy + 0x48u) | 8u);
    return true;
}

/* @routine $0069CA
 * A state that does nothing. */
void sor1_state_none_69ca(uint32_t object) { (void)object; }

/* @routine $0038A6
 * Weaker gravity: $0.38 more downward speed (+$24). */
void sor1_gravity_weak(uint32_t object) { sor1_w32(object + 0x24u, sor1_r32(object + 0x24u) + 0x3800u); }

/* @routine $002E32
 * With weapon $A or $B (+$60; they go from 8 to $C), use the next animation but one (+8)
 * in place of $28-$2B and $30-$33. */
void sor1_weapon_animation(uint32_t player) {
    const uint16_t offset = sor1_r16(player + 8u);
    if ((offset & 0xFFFCu) != 0x28u && (offset & 0xFFFCu) != 0x30u) return;
    const uint8_t weapon = sor1_r8(player + 0x60u);
    if (weapon == 0x0Au || weapon == 0x0Bu) sor1_w16(player + 8u, (uint16_t)(offset + 4u));
}
