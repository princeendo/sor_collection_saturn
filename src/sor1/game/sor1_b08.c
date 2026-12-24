/* Batch 8: players hitting each other, how an enemy is made and aims, the street's
 * edges, a grab's timer and jumps. */
#include "sor1_game.h"

static bool apart(uint32_t a, uint32_t b) {
    return (int16_t)sor1_r16(a) > (int16_t)sor1_r16(b + 2u) || (int16_t)sor1_r16(a + 2u) < (int16_t)sor1_r16(b);
}

/* @routine $00450C
 * The blow of player `by` (box +$64) against the body of `other` (box +$70), when both
 * may hit each other. `move` and `other_move` are the kinds of their moves; kind 2 never
 * hits here while +$34 of `by` is 0. A blow gives +$7C, +$7D (how `other` falls) and +$7E (each other). */
void sor1_player_blow(uint32_t by, uint32_t other, uint8_t move, uint8_t other_move) {
    const uint32_t hit = by + 0x64u, body = other + 0x70u;
    if (apart(hit + 8u, body + 8u) || apart(hit, body) || apart(hit + 4u, body + 4u)) return;
    if (sor1_r8(by + 0x34u) == 0u) {
        if (move == 2u || other_move == 2u) return;
        sor1_w8(by + 0x7Cu, 3u);
        sor1_w8(other + 0x7Cu, 1u);
        sor1_w8(other + 0x7Du, ((sor1_r16(by + 8u) ^ sor1_r16(other + 8u)) & 2u) != 0u ? 2u : 3u);
    } else {
        sor1_w8(by + 0x7Cu, 2u);
        sor1_w8(other + 0x7Cu, 1u);
        const uint32_t at = 0x00423Cu + ((uint32_t)sor1_r16(by + 8u) >> 1 & 0xFEu);
        const uint32_t moves = 0x00423Cu + sor1_be16(sor1_data(at, 2u));
        const uint8_t row = sor1_data(moves + sor1_r8(by + 0x50u), 1u)[0];
        sor1_w8(other + 0x7Du, sor1_data(moves + 3u + (uint8_t)(row + sor1_r8(by + 0x0Au)), 1u)[0] >> 4);
    }
    sor1_w16(by + 0x7Eu, other & 0xFFFFu);
    sor1_w16(other + 0x7Eu, by & 0xFFFFu);
}

/* @routine $0093B4
 * An enemy's +$39, for its kind and its +$49 (0-2). */
void sor1_enemy_39(uint32_t enemy, uint16_t kind) {
    sor1_w8(enemy + 0x39u, sor1_data(0x027010u + (uint8_t)(kind * 3u + sor1_r8(enemy + 0x49u)), 1u)[0]);
}

/* @routine $0093CE
 * An enemy's strength (+$33, +$38) and +$34, for its kind and its +$49; +$33 and +$34 get 4
 * more at the highest difficulty. */
void sor1_enemy_strength(uint32_t enemy, uint16_t kind) {
    const uint8_t *row = sor1_data(0x026FCEu + (uint8_t)(kind * 6u + sor1_r8(enemy + 0x49u)), 4u);
    const uint8_t more = sor1_r16(0xFFFFC6u) == 3u ? 4u : 0u;
    sor1_w8(enemy + 0x38u, row[0]);
    sor1_w8(enemy + 0x33u, (uint8_t)(row[0] + more));
    sor1_w8(enemy + 0x34u, (uint8_t)(row[3] + more));
}

/* @routine $009406
 * The tile word of an enemy of `kind`: its patterns' place in the list of loaded ones at
 * $FFFA60 (300 tiles each from $130), and the palette, 1 or 2, that has its colours. */
uint16_t sor1_enemy_tile(uint32_t enemy, uint16_t kind) {
    const uint8_t art = sor1_data(0x000A4Eu + kind, 1u)[0] & 0x7Fu;
    uint16_t tile = 0x130u;
    for (uint32_t at = 0xFFFA60u; sor1_r8(at) != art; at++) tile = (uint16_t)(tile + 0x12Cu);
    const uint8_t colours = sor1_data(0x000A5Au + kind, 1u)[0];
    const bool first = (colours & 0x80u) != 0u || (uint8_t)(colours + sor1_r8(enemy + 0x49u)) == sor1_r8(0xFFFA6Au);
    return (uint16_t)(tile + (first ? 0x2000u : 0x4000u));
}

/* @routine $00945A
 * Two distances of an enemy, +$68 and +$66, from the two digits of its +$41. */
void sor1_enemy_reach(uint32_t enemy) {
    const uint8_t digits = sor1_r8(enemy + 0x41u);
    sor1_w16(enemy + 0x68u, (uint16_t)(int16_t)(int8_t)sor1_data(0x009484u + (digits & 0x0Fu), 1u)[0]);
    sor1_w16(enemy + 0x66u, sor1_data(0x009484u + (digits >> 4), 1u)[0]);
}

static int16_t distance(uint32_t player, uint32_t object) {
    const int16_t d = (int16_t)(uint16_t)(sor1_r16(player + 0x10u) - sor1_r16(object + 0x10u));
    return d < 0 ? (int16_t)-d : d;
}

/* @routine $0096EC
 * Aim an object (+$42) at the nearer player, or the only one. With no player in the
 * game it goes to state 4 instead: false. */
bool sor1_aim(uint32_t object) {
    const uint8_t playing = sor1_r8(0xFFFF18u);
    if (playing == 0u) {
        sor1_w16(object + 0x30u, 0x0402u);
        return false;
    }
    const bool first = playing == 3u ? distance(0xFFB880u, object) > distance(0xFFB800u, object) : (playing & 1u) != 0u;
    sor1_w16(object + 0x42u, first ? 0xB800u : 0xB880u);
    return true;
}

/* @routine $009842
 * The direction from (x, y) to (to_x, to_y): the octant (bit 0 x falls, bit 1 y falls,
 * bit 2 steeper than 45 degrees) and in `slope` the smaller part over the larger, in
 * 64ths, at most 63. */
uint8_t sor1_direction(uint16_t to_x, uint16_t to_y, uint16_t x, uint16_t y, uint8_t *slope) {
    uint8_t octant = 0u;
    uint16_t dx = (uint16_t)(to_x - x), dy = (uint16_t)(to_y - y);
    if ((int16_t)to_x < (int16_t)x) {
        octant |= 1u;
        dx = (uint16_t)-dx;
    }
    if ((dy & 0x8000u) != 0u && (y & 0x8000u) == 0u) {
        octant |= 2u;
        dy = (uint16_t)-dy;
    }
    if (dy >= dx) {
        octant |= 4u;
        const uint16_t t = dx;
        dx = dy;
        dy = t;
    }
    const uint32_t part = (uint32_t)(int32_t)(int16_t)dy << 6;
    uint32_t q = dx == 0u ? 0u : part / dx;
    if (q > 0xFFFFu) q = part;
    *slope = (q & 0xFFu) > 0x3Fu ? 0x3Fu : (uint8_t)(q & 0xFFu);
    return octant;
}

/* @routine $009F96
 * Move an object by its X speed; true, and not moved, at the end of the stage's
 * street. */
bool sor1_step_x(uint32_t object) {
    const uint16_t stage = sor1_r16(0xFFFF02u);
    const int32_t speed = (int32_t)sor1_r32(object + 0x1Cu);
    const uint32_t to = sor1_r32(object + 0x10u) + (uint32_t)speed;
    const bool end = speed >= 0 ? (int32_t)to >= (stage == 7u ? 0x14000000 : 0x15100000)
                                : stage == 6u ? (int32_t)to <= 0x02F00000 : (int32_t)to < 0;
    if (!end) sor1_w32(object + 0x10u, to);
    return end;
}

/* @routine $00A00E
 * The same for the depth. */
bool sor1_step_depth(uint32_t object) {
    const uint32_t to = sor1_r32(object + 0x14u) + sor1_r32(object + 0x20u);
    const int32_t front = sor1_r16(0xFFFF02u) == 6u ? 0x00A00000 : 0x00700000;
    if ((int32_t)to < 0x00020000 || (int32_t)to >= front) return true;
    sor1_w32(object + 0x14u, to);
    return false;
}

/* @routine $00AB88
 * Whether the span at `at` of `size` (two signed bytes: its start and its length) meets
 * the one held as two words at `span` - 2 and `span`. */
bool sor1_span_meets(uint32_t span, uint32_t size, uint16_t at) {
    const uint8_t *bytes = sor1_data(size, 2u);
    const uint16_t from = (uint16_t)(at + (uint32_t)(int32_t)(int8_t)bytes[0]);
    const uint16_t to = (uint16_t)(from + (uint32_t)(int32_t)(int8_t)bytes[1]);
    return (int16_t)from <= (int16_t)sor1_r16(span) && (int16_t)to >= (int16_t)sor1_r16(span - 2u);
}

/* @routine $010D1A
 * Whether a player is in play ($010D1A asks for player 2). */
bool sor1_player_in(uint32_t player) { return sor1_r8(player) == 1u; }

/* @routine $003832
 * A player's jump: the speed up (+$24), by who it is. */
void sor1_jump_speed(uint32_t player) {
    sor1_w32(player + 0x24u, sor1_be32(sor1_data(0x003842u + sor1_r8(player + 0x50u) * 4u, 4u)));
}

/* @routine $0038C0
 * Steer a jump with left and right (+$54), to at most 3.5 pixels a frame. */
void sor1_jump_steer(uint32_t player) {
    const uint8_t pad = sor1_r8(player + 0x54u);
    int32_t speed;
    if ((pad & 8u) != 0u) {
        sor1_w8(player + 0x30u, sor1_r8(player + 0x30u) & 0xFEu);
        sor1_w8(player + 9u, sor1_r8(player + 9u) & 0xFDu);
        speed = 0x6000;
    } else if ((pad & 4u) != 0u) {
        sor1_w8(player + 0x30u, sor1_r8(player + 0x30u) | 1u);
        sor1_w8(player + 9u, sor1_r8(player + 9u) | 2u);
        speed = -0x6000;
    } else {
        return;
    }
    speed = (int32_t)(sor1_r32(player + 0x1Cu) + (uint32_t)speed);
    if (speed < -0x38000) speed = -0x38000;
    if (speed > 0x38000) speed = 0x38000;
    sor1_w32(player + 0x1Cu, (uint32_t)speed);
}

/* @routine $0035DC
 * A player's cry. */
void sor1_player_cry(uint32_t player) {
    sor1_sound_queue(sor1_data(0x0106D6u + sor1_r8(player + 0x50u), 1u)[0]);
}

/* @routine $0021B4
 * Hold a player still for five frames after a blow that hit (+$7C is 2): this one, which
 * sets +$4F to 4, and the four that count it down. True
 * while held. */
bool sor1_blow_holds(uint32_t player) {
    const uint8_t flags = sor1_r8(player + 0x59u);
    if ((flags & 0x80u) != 0u) {
        const uint8_t left = (uint8_t)(sor1_r8(player + 0x4Fu) - 1u);
        sor1_w8(player + 0x4Fu, left);
        if (left == 0u) sor1_w8(player + 0x59u, flags & 0x7Fu);
        return true;
    }
    if (sor1_r8(player + 0x7Cu) != 2u) return false;
    sor1_w8(player + 0x59u, flags | 0x80u);
    sor1_w8(player + 0x4Fu, 4u);
    return true;
}
