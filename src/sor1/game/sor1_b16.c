/* Batch 16: enemies that hold and throw a player ($3E, $50 and $5C name the
 * other object), a ripple of lines, and a player's lives. */
#include "sor1_game.h"

/* @routine $00F93C
 * Where an object goes (+$60, +$62): the depth of the one at +$42, and an X left or
 * right of the screen's middle. Kind (+$40) 2 takes the side it is on ($60 off, +$77:
 * 1 on the left); kinds 1 and 0 the side in the +$77 of the object at +$70 ($80 and $A0
 * off). */
void sor1_side_place(uint32_t object) {
    const uint16_t middle = (uint16_t)(sor1_r16(0xFFE002u) + 0xA0u);
    const uint8_t kind = sor1_r8(object + 0x40u);
    uint16_t off = kind == 2u ? 0x60u : kind != 0u ? 0x80u : 0xA0u;
    bool left;
    sor1_w16(object + 0x62u, sor1_r16(sor1_r16(object + 0x42u) + 0x14u));
    if (kind == 2u) {
        left = (int16_t)middle >= (int16_t)sor1_r16(object + 0x10u);
        sor1_w8(object + 0x77u, left ? 1u : 0u);
    } else {
        left = sor1_r8(sor1_r16(object + 0x70u) + 0x77u) != 0u;
    }
    sor1_w16(object + 0x60u, (uint16_t)(left ? middle - off : middle + off));
}

/* @routine $00708A
 * Every four frames ($FFFA5F), the next of five colours ($FFFA5E) from $0070BA. */
void sor1_five_colours(void) {
    const uint8_t left = (uint8_t)(sor1_r8(0xFFFA5Fu) - 1u);
    sor1_w8(0xFFFA5Fu, left);
    if (left < 0x80u) return;
    sor1_w8(0xFFFA5Fu, 3u);
    uint8_t step = (uint8_t)(sor1_r8(0xFFFA5Eu) + 1u);
    if (step >= 5u) step = 0u;
    sor1_w8(0xFFFA5Eu, step);
    (void)sor1_palette_load(0x0070BAu + step * 2u);
}

static uint32_t long_far(uint32_t a, uint32_t b) {
    const uint32_t d = sor1_r32(a) - sor1_r32(b);
    return (d & 0x80000000u) != 0u ? 0u - d : d;
}

/* @routine $0129F8
 * Aim an object (+$5C) at a player: by the word $FFFF18 (0 and 1: player 1, 2: player
 * 2), or else at the one in play, or the nearer of two in X. */
void sor1_aim_word(uint32_t object) {
    const uint16_t playing = sor1_r16(0xFFFF18u);
    bool first = playing < 2u;
    if (playing > 2u) {
        if (sor1_r8(0xFFB880u) != 1u) {
            first = true;
        } else if (sor1_r8(0xFFB800u) == 1u) {
            const uint32_t nearer = long_far(0xFFB810u, object + 0x10u) - long_far(0xFFB890u, object + 0x10u);
            first = (nearer & 0x80000000u) != 0u;
        }
    }
    sor1_w16(object + 0x5Cu, first ? 0xB800u : 0xB880u);
}

/* @routine $012A4E
 * The way from an object to the one it aims at (+$5C): 1 or -1 in X (D7), and in depth
 * (D7's high word). */
int16_t sor1_aim_way(uint32_t object, int16_t *depth) {
    const uint32_t at = sor1_r16(object + 0x5Cu);
    *depth = ((sor1_r32(at + 0x14u) - sor1_r32(object + 0x14u)) & 0x80000000u) != 0u ? -1 : 1;
    return ((sor1_r32(at + 0x10u) - sor1_r32(object + 0x10u)) & 0x80000000u) != 0u ? -1 : 1;
}

/* @routine $01455C
 * The strength (+$33, +$34) of an enemy, by the difficulty. With a number in +$40's low
 * digit, +$34 is 2 more, and so is +$32 when +$49's high digit is 2; without, the enemy
 * goes in the place at $FFF502 or, by its +$41, $FFF508. */
void sor1_pair_strength(uint32_t enemy) {
    const uint8_t *row = sor1_data(0x0145AEu + sor1_r16(0xFFFFC6u) * 2u, 2u);
    const bool numbered = (sor1_r8(enemy + 0x40u) & 0x0Fu) != 0u;
    sor1_w8(enemy + 0x33u, row[0]);
    sor1_w8(enemy + 0x34u, (uint8_t)(row[1] + (numbered ? 2u : 0u)));
    if (numbered) {
        if (sor1_r8(enemy + 0x49u) >> 4 == 2u) sor1_w16(enemy + 0x32u, (uint16_t)(sor1_r16(enemy + 0x32u) + 2u));
    } else if (sor1_r8(enemy + 0x41u) == 0u) {
        sor1_w16(0xFFF50Eu, 6u);
        sor1_w16(0xFFF502u, enemy & 0xFFFFu);
    } else {
        sor1_w16(0xFFF50Eu, 7u);
        sor1_w16(0xFFF508u, enemy & 0xFFFFu);
    }
}

/* @routine $0145B6
 * The first other object of type $30, into +$52; 0 when there is none. */
void sor1_find_30(uint32_t object) {
    uint16_t found = 0u;
    for (uint32_t at = 0xB900u; at < 0xC900u && found == 0u; at += 0x80u) {
        if (sor1_r8(at) == 0x30u && at != (object & 0xFFFFu)) found = (uint16_t)at;
    }
    sor1_w16(object + 0x52u, found);
}

/* Copy X, depth and height with their fractions. */
static void place_copy(uint32_t to, uint32_t from) {
    for (uint32_t i = 0x10u; i < 0x1Cu; i += 4u) sor1_w32(to + i, sor1_r32(from + i));
}

/* @routine $01569C
 * Put the object at +$50 with this one, moved in X and height by pair `pair` of the
 * table at $035054. */
void sor1_other_with(uint32_t object, uint16_t pair) {
    const uint32_t other = sor1_r16(object + 0x50u);
    const uint8_t *add = sor1_data(0x035054u + (uint32_t)(int32_t)(int16_t)(uint16_t)(pair * 4u), 4u);
    place_copy(other, object);
    sor1_w16(other + 0x10u, (uint16_t)(sor1_r16(other + 0x10u) + sor1_be16(add)));
    sor1_w16(other + 0x18u, (uint16_t)(sor1_r16(other + 0x18u) + sor1_be16(add + 2)));
}

/* @routine $0156E0
 * Face an object and the one at +$50 the way this one moves in X. */
void sor1_both_face(uint32_t object) {
    const uint32_t other = sor1_r16(object + 0x50u);
    const uint8_t left = (sor1_r16(object + 0x1Cu) & 0x8000u) != 0u ? 2u : 0u;
    sor1_w8(object + 9u, (uint8_t)((sor1_r8(object + 9u) & 0xFDu) | left));
    sor1_w8(other + 9u, (uint8_t)((sor1_r8(other + 9u) & 0xFDu) | left));
}

static uint16_t word_far(uint32_t a, uint32_t b) {
    const uint16_t d = (uint16_t)(sor1_r16(a) - sor1_r16(b));
    return (d & 0x8000u) != 0u ? (uint16_t)-d : d;
}

/* @routine $012A78
 * Whether an object is `x` or more (2) and `depth` or more (1) away from the one it aims
 * at (+$5C): both bits in the result (D7). `far_x` gets the distance in X (D0). */
uint8_t sor1_aim_far(uint32_t object, uint16_t x, uint16_t depth, uint16_t *far_x) {
    const uint32_t at = sor1_r16(object + 0x5Cu);
    const uint16_t far_depth = word_far(at + 0x14u, object + 0x14u);
    *far_x = word_far(at + 0x10u, object + 0x10u);
    return (uint8_t)(((uint16_t)(far_depth - depth) < 0x8000u ? 1u : 0u) | ((uint16_t)(*far_x - x) < 0x8000u ? 2u : 0u));
}

/* @routine $014E5E
 * Begin step +$5A of a throw: its time (+$54), and move the one held (+$5C) in X, the way
 * +$58 says, and in height. */
void sor1_throw_step(uint32_t object) {
    const uint32_t step = sor1_r8(object + 0x5Au), held = sor1_r16(object + 0x5Cu);
    const uint16_t x = sor1_be16(sor1_data(0x014E92u + step * 2u, 2u));
    const uint16_t height = sor1_be16(sor1_data(0x014E9Au + step * 2u, 2u));
    const bool back = (sor1_r16(object + 0x58u) & 0x8000u) != 0u;
    sor1_w16(object + 0x54u, sor1_data(0x014E8Eu + step, 1u)[0]);
    sor1_w16(held + 0x10u, (uint16_t)(sor1_r16(held + 0x10u) + (back ? x : 0u - x)));
    sor1_w16(held + 0x18u, (uint16_t)(sor1_r16(held + 0x18u) + height));
}

/* @routine $012AEA
 * Put an object where the one at +$3E is. */
void sor1_place_3e(uint32_t object) { place_copy(object, sor1_r16(object + 0x3Eu)); }

/* @routine $015604
 * Speeds that throw an object up and the way the one at +$5C faces; +$5E is added to its speed in X
 * by sor1_bounce(). */
void sor1_thrown_speed(uint32_t object) {
    const bool left = (sor1_r8(sor1_r16(object + 0x5Cu) + 9u) & 2u) != 0u;
    sor1_w32(object + 0x5Eu, left ? 0u - 0x3000u : 0x3000u);
    sor1_w32(object + 0x24u, 0xFFF80000u);
    sor1_w32(object + 0x1Cu, left ? 0u - 0x38000u : 0x38000u);
}

/* @routine $0129DE
 * Count +$54 down; at 0 leave the list of five, and go to state $A. */
void sor1_wait_state_a(uint32_t object) {
    const uint16_t left = (uint16_t)(sor1_r16(object + 0x54u) - 1u);
    sor1_w16(object + 0x54u, left);
    if (left != 0u) return;
    sor1_list_leave(object);
    sor1_w8(object + 0x5Bu, 0u);
    sor1_w8(object + 0x30u, 0x0Au);
}

/* @routine $015220
 * Move an object in X (back when `way` is negative) and height by row `row` of the tables
 * from $035060 of the player at +$5C (by its character), at that player's frame. */
void sor1_held_offset(uint32_t object, uint16_t row, int16_t way) {
    const uint32_t player = sor1_r16(object + 0x5Cu), tables = 0x035060u;
    const uint32_t who = tables + sor1_r8(player + 0x50u) * 2u;
    const uint32_t at = tables + (uint32_t)(int32_t)(int16_t)(uint16_t)(row * 8u + sor1_r8(player + 0x0Au) * 2u);
    const uint16_t x = sor1_be16(sor1_data(at + sor1_be16(sor1_data(who, 2u)), 2u));
    const uint16_t height = sor1_be16(sor1_data(at + sor1_be16(sor1_data(who + 6u, 2u)), 2u));
    sor1_w16(object + 0x10u, (uint16_t)(sor1_r16(object + 0x10u) + (way < 0 ? 0u - x : x)));
    sor1_w16(object + 0x18u, (uint16_t)(sor1_r16(object + 0x18u) + height));
}

static uint16_t half(uint16_t v) { return (uint16_t)(v >> 1 | (v & 0x8000u)); }

/* @routine $0191E0
 * A step of a ripple in the lines of plane B: the 32 offsets at $FF5100 move up one, the
 * last taking the next of $FFFC1C (whose speed $FFFC18 turns every $FFFB32 steps), and
 * those before at $FF5000 set the lines at $FF5800; the lines at $FF5A00 stay flat. */
void sor1_ripple_step(void) {
    const uint16_t turn = (uint16_t)(sor1_r16(0xFFFB34u) - 1u);
    sor1_w16(0xFFFB34u, turn != 0u ? turn : sor1_r16(0xFFFB32u));
    if (turn == 0u) sor1_w32(0xFFFC18u, 0u - sor1_r32(0xFFFC18u));
    for (uint32_t i = 0; i < 0x7Cu; i += 4u) sor1_w32(0xFF5000u + i, sor1_r32(0xFF5100u + i));
    for (uint32_t i = 0; i < 0x7Cu; i += 4u) sor1_w32(0xFF5100u + i, sor1_r32(0xFF5104u + i));
    const uint32_t next = sor1_r32(0xFFFC1Cu) + sor1_r32(0xFFFC18u);
    sor1_w32(0xFFFC1Cu, next);
    sor1_w32(0xFF517Cu, next);

    const uint16_t flat = (uint16_t)(0u - sor1_r16(0xFFE002u)), slow = half(flat);
    uint32_t to = 0xFF5800u;
    for (uint32_t i = 0; i < 98u; i++, to += 2u) sor1_w16(to, slow);
    for (uint32_t i = 0; i < 32u; i++, to += 2u) {
        const uint16_t ripple = (uint16_t)(0u - sor1_r16(0xFF5000u + i * 4u));
        sor1_w16(to, (uint16_t)((i < 8u ? half(ripple) : ripple) + slow));
    }
    for (uint32_t i = 0; i < 256u; i++) sor1_w16(0xFF5A00u + i * 2u, flat);
}

/* @routine $003448
 * Take a life from a player, if one is left, and show the panel's counts. */
void sor1_life_take(uint32_t player) {
    const uint32_t end = (player & 0xFFFFu) == 0xB800u ? 0xFFFF21u : 0xFFFF24u;
    if (sor1_r8(end - 1u) != 0u) sor1_decimal_add(end, 0x0Cu);
    sor1_panel_counts(player);
}

/* @routine $0106DA
 * A player's other cry. */
void sor1_player_cry_2(uint32_t player) {
    sor1_sound_queue(sor1_data(0x0106E6u + sor1_r8(player + 0x50u), 1u)[0]);
}
