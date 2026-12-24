/* Batch 12: the players' blows on each other, a flashing palette, objects beside another, how an enemy
 * is made, faces and aims, hit tests, the random number and the score. */
#include "sor1_game.h"

/* @routine $004478
 * Let two players in play hit each other, each on every other call first ($FFFA20). Not
 * while $FFFA1A is set, bit 1 of either's +$4B or +$59 is, or the table of states at
 * $0045D4 says no for either. */
void sor1_player_blows(void) {
    const uint32_t one = 0xFFB800u, two = 0xFFB880u;
    if (sor1_r16(0xFFFA1Au) != 0u) return;
    if (((sor1_r8(one + 0x4Bu) | sor1_r8(two + 0x4Bu) | sor1_r8(one + 0x59u) | sor1_r8(two + 0x59u)) & 2u) != 0u) return;
    if (sor1_r8(0xFFFF18u) != 3u) return;
    const uint8_t move = sor1_data(0x0045D4u + (sor1_r8(one + 0x30u) >> 1), 1u)[0] & 0x7Fu;
    if (move == 0u) return;
    const uint8_t other_move = sor1_data(0x0045D4u + (sor1_r8(two + 0x30u) >> 1), 1u)[0] & 0x7Fu;
    if (other_move == 0u) return;
    const uint8_t turn = sor1_r8(0xFFFA20u);
    sor1_w8(0xFFFA20u, turn ^ 1u);
    if ((turn & 1u) != 0u) {
        sor1_player_blow(two, one, move, other_move);
        sor1_player_blow(one, two, move, other_move);
    } else {
        sor1_player_blow(one, two, move, other_move);
        sor1_player_blow(two, one, move, other_move);
    }
}

/* @routine $011346
 * While $FFFA0C is set and $FFFA5D is not, take the next of five steps ($FFFB1A) every
 * $FFFA0A frames: the address of its $180 bytes at $FF8000 goes to $FFFB1C, and its
 * colours to the shown palette. */
void sor1_flash_step(void) {
    if (sor1_r8(0xFFFA5Du) != 0u || sor1_r8(0xFFFA0Cu) == 0u) return;
    const uint8_t left = (uint8_t)(sor1_r8(0xFFFA0Bu) - 1u);
    sor1_w8(0xFFFA0Bu, left);
    if (left != 0u) return;
    sor1_w8(0xFFFA0Bu, sor1_r8(0xFFFA0Au));
    uint16_t step = (uint16_t)(sor1_r16(0xFFFB1Au) + 1u);
    if (step >= 5u) step = 0u;
    sor1_w16(0xFFFB1Au, step);
    sor1_w16(0xFFFB1Cu, (uint16_t)(0x8000u + sor1_data(0x011398u + step, 1u)[0] * 0x180u));
    sor1_palette_load(0x01139Eu + step * 8u);
}

static uint16_t signed_byte(uint32_t addr) { return (uint16_t)(int16_t)(int8_t)sor1_data(addr, 1u)[0]; }

/* @routine $006652
 * Make an object of type $E beside another, numbered one more than its +$56, which gives
 * the distances. `side` (+$B) is 1 or, for the left, -1. With no free object the other's
 * state (+$30) goes down by one. */
void sor1_side_object(uint32_t object, uint8_t side) {
    uint32_t made;
    if (!sor1_free_d100(&made)) {
        sor1_w8(object + 0x30u, sor1_r8(object + 0x30u) - 1u);
        sor1_w16(object + 0x50u, 1u);
        return;
    }
    const uint16_t number = (uint16_t)(sor1_r16(object + 0x56u) + 1u);
    const uint32_t at = (uint32_t)(int32_t)(int16_t)number;
    const uint16_t across = signed_byte(0x0066B4u + at);
    sor1_w16(made + 0x56u, number);
    sor1_w8(made, 0x0Eu);
    sor1_w16(made + 0x10u, (uint16_t)(sor1_r16(object + 0x10u) + ((side & 0x80u) != 0u ? 0u - across : across)));
    sor1_w16(made + 0x14u, (uint16_t)(sor1_r16(object + 0x14u) + signed_byte(0x0066A5u + at)));
    sor1_w16(made + 0x18u, sor1_r16(object + 0x18u));
    sor1_w8(made + 0x0Bu, side);
}

/* @routine $00938C
 * Give an enemy what its type (from $20) sets: its reach, strength and +$39. Returns its
 * animations (A1), and in `*tile` its tile word (D1). */
uint32_t sor1_enemy_make(uint32_t enemy, uint16_t *tile) {
    const uint16_t kind = (uint8_t)(sor1_r8(enemy) - 0x20u);
    sor1_enemy_reach(enemy);
    sor1_enemy_strength(enemy, kind);
    sor1_enemy_39(enemy, kind);
    *tile = sor1_enemy_tile(enemy, kind);
    return sor1_be32(sor1_data(0x027032u + kind * 4u, 4u));
}

/* @routine $0096C0
 * Start animation `offset` of an object's own table (+4), its bit 1 made to face the
 * object's target (+$42). Returns whether it faces left. */
bool sor1_animation_face(uint32_t object, uint16_t offset) {
    const bool left = (int16_t)sor1_r16(sor1_r16(object + 0x42u) + 0x10u) <= (int16_t)sor1_r16(object + 0x10u);
    offset = left ? offset | 2u : (uint16_t)(offset & ~2u);
    sor1_animation_start(object, sor1_r32(object + 4u), offset);
    return left;
}

/* @routine $00982C
 * The speeds from (x, y) to (to_x, to_y) at `speed` in all (256ths of a pixel), a pixel
 * less from 3 up at the lowest difficulty. */
void sor1_speed_to(uint16_t to_x, uint16_t to_y, uint16_t x, uint16_t y, uint16_t speed, uint32_t *speed_x,
                   uint32_t *speed_y) {
    if (sor1_r16(0xFFFFC6u) == 0u && speed >= 0x300u) speed = (uint16_t)(speed - 0x100u);
    uint8_t slope;
    const uint8_t octant = sor1_direction(to_x, to_y, x, y, &slope);
    uint16_t less = 0u, more = speed;
    if (slope != 0u) {
        const uint8_t *part = sor1_data(0x02705Eu + slope * 4u, 4u);
        less = (uint16_t)((uint32_t)sor1_be16(part) * speed >> 16);
        more = (uint16_t)((uint32_t)sor1_be16(part + 2) * speed >> 16);
    }
    const bool steep = (octant & 4u) != 0u;
    const uint16_t across = steep ? less : more, down = steep ? more : less;
    *speed_x = (uint32_t)(int32_t)(int16_t)((octant & 1u) != 0u ? 0u - across : across) << 8;
    *speed_y = (uint32_t)(int32_t)(int16_t)((octant & 2u) != 0u ? 0u - down : down) << 8;
}

/* @routine $00AB24
 * Whether box `box` of an object meets the three spans at `spans` - 2 (X, depth, height).
 * The boxes are at $01ABA8 for type $58, else at $01A68E, five bytes each. */
bool sor1_box_meets(uint32_t object, uint32_t spans, uint16_t box) {
    const uint32_t at = (sor1_r8(object) == 0x58u ? 0x01ABA8u : 0x01A68Eu) + (uint32_t)(int32_t)(int16_t)(uint16_t)(box * 5u);
    return sor1_span_meets(spans, at, sor1_r16(object + 0x10u)) &&
           sor1_span_meets(spans + 4u, 0x01AB8Eu + sor1_data(at + 2u, 1u)[0] * 2u, sor1_r16(object + 0x14u)) &&
           sor1_span_meets(spans + 8u, at + 3u, sor1_r16(object + 0x18u));
}

/* @routine $010CF4
 * Whether every player in the game ($FFFF18) is in play; false with none. */
bool sor1_players_in(void) {
    const uint8_t playing = sor1_r8(0xFFFF18u);
    return playing != 0u && ((playing & 1u) == 0u || sor1_player_in(0xFFB800u)) &&
           ((playing & 2u) == 0u || sor1_player_in(0xFFB880u));
}

/* @routine $00AD18
 * sor1_ground() at `dx` to the side. */
uint8_t sor1_ground_x(uint32_t object, uint16_t dx, uint16_t *height) { return sor1_ground(object, dx, 0u, 0u, height); }

/* @routine $0104D8
 * The next random number, from the last one's state at $FFFF40. */
uint16_t sor1_random(void) {
    uint32_t state = sor1_r32(0xFFFF40u);
    if (state == 0u) state = 0x2A6D365Au;
    state *= 41u;
    const uint16_t sum = (uint16_t)(state + (state >> 16));
    sor1_w32(0xFFFF40u, (uint32_t)sum << 16 | (state & 0xFFFFu));
    return sum;
}

/* @routine $00399A
 * Turn a player to the side held on the pad (+$54), left first. */
void sor1_turn(uint32_t player) {
    const uint8_t pad = sor1_r8(player + 0x54u);
    if ((pad & 0x0Cu) == 0u) return;
    const uint8_t left = (pad & 4u) != 0u ? 1u : 0u;
    sor1_w8(player + 0x30u, (uint8_t)((sor1_r8(player + 0x30u) & 0xFEu) | left));
    sor1_w8(player + 9u, (uint8_t)((sor1_r8(player + 9u) & 0xFDu) | left << 1));
}

/* @routine $004462
 * Sound $A6 at frame 1 of an animation, if +$51 is set. */
void sor1_frame1_sound(uint32_t player) {
    if (sor1_r8(player + 0x51u) != 0u && sor1_r8(player + 0x0Au) == 1u) sor1_sound_queue(0xA6u);
}

/* @routine $0092AC
 * Put an object off the screen (its X there, +$28, not in $80-$1BF) in state 7: true. */
bool sor1_off_screen(uint32_t object) {
    const uint16_t x = sor1_r16(object + 0x28u);
    if (x >= 0x80u && x < 0x1C0u) return false;
    sor1_w16(object + 0x30u, 0x0700u);
    return true;
}

/* @routine $00997E
 * An enemy's cry, once (bit 4 of +$48): type $26's own, else one of two by its X. */
void sor1_enemy_cry(uint32_t enemy) {
    const uint8_t flags = sor1_r8(enemy + 0x48u);
    if ((flags & 0x10u) != 0u) return;
    sor1_w8(enemy + 0x48u, flags | 0x10u);
    sor1_sound_queue(sor1_r8(enemy) == 0x26u ? 0xD5u : (sor1_r8(enemy + 0x11u) & 1u) != 0u ? 0xD9u : 0xD8u);
}

/* @routine $009654
 * Choose where an enemy goes (+$60, +$62) to stand by its target (+$42): +$66 to its own
 * side, and +$68 in depth, or as far the other way off the street. With the target not in
 * play it goes to state 1. $00E560 reads the X (D0), which then stays as it was. */
void sor1_place_by_target(uint32_t enemy, uint16_t *x) {
    const uint32_t target = sor1_r16(enemy + 0x42u);
    if (sor1_r8(target) != 1u) {
        sor1_w16(enemy + 0x30u, 0x0100u);
        return;
    }
    const uint16_t reach = sor1_r16(enemy + 0x68u), side = sor1_r16(enemy + 0x66u);
    const uint16_t depth = sor1_r16(target + 0x14u), at = sor1_r16(target + 0x10u);
    const uint16_t to = (uint16_t)(depth + reach);
    sor1_w16(enemy + 0x62u, to < 0x70u ? to : (uint16_t)(depth - reach));
    *x = (uint16_t)((int16_t)at < (int16_t)sor1_r16(enemy + 0x10u) ? at + side : at - side);
    sor1_w16(enemy + 0x60u, *x);
}

/* @routine $009E4C
 * Face an object to its target (+$42; $00ECC4 reads that address in A1). */
void sor1_face_target(uint32_t object) {
    const bool left = (int16_t)sor1_r16(sor1_r16(object + 0x42u) + 0x10u) <= (int16_t)sor1_r16(object + 0x10u);
    sor1_w8(object + 9u, (uint8_t)((sor1_r8(object + 9u) & 0xFDu) | (left ? 2u : 0u)));
}

/* @routine $010DA6
 * Add entry `index` of the table at $010DDA to the three decimal (BCD) bytes before `end`.
 * Past 999999 they stay at 999900, unless the entry takes away. */
void sor1_score_add_entry(uint32_t end, uint16_t index) {
    const uint8_t *entry = sor1_data(0x010DDAu + (uint32_t)(int32_t)(int16_t)(uint16_t)(index * 4u), 4u);
    uint32_t carry = 0u;
    for (uint32_t i = 1u; i <= 3u; i++) {
        const uint32_t a = sor1_r8(end - i), b = entry[4u - i];
        uint32_t sum = a + b + carry;
        if ((a & 0x0Fu) + (b & 0x0Fu) + carry > 9u) sum += 6u;
        carry = sum > 0x9Fu ? 1u : 0u;
        if (carry != 0u) sum += 0x60u;
        sor1_w8(end - i, (uint8_t)sum);
    }
    if (carry != 0u && (entry[0] & 0x80u) == 0u) sor1_w32(end - 4u, 0x00999900u);
}
