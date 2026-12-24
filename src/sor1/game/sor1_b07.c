/* Batch 7: the play area's edges, free objects, the pause, colour cycles, hit boxes,
 * block columns and small object helpers. */
#include "sor1_game.h"

static uint16_t clamp(uint16_t v, int32_t low, int32_t high) {
    const int32_t s = (int16_t)v;
    return s < low ? (uint16_t)low : s > high ? (uint16_t)high : v;
}

/* @routine $0043D2
 * Keep a player on the screen (X, unless $FFFA73 is set or `states`, by +$30, says
 * no) and on the street (depth). */
void sor1_player_edges(uint32_t player, uint32_t states) {
    if (sor1_r8(player) == 0u) return;
    if (sor1_data(states + (sor1_r8(player + 0x30u) >> 1), 1u)[0] < 0x80u && sor1_r8(0xFFFA73u) == 0u) {
        const int32_t left = (int16_t)(uint16_t)(sor1_r16(0xFFE002u) + 0x20u);
        sor1_left_d2 = 0x20u;
        sor1_w16(player + 0x10u, clamp(sor1_r16(player + 0x10u), left, left + 0x100));
    }
    const int32_t front = sor1_r16(0xFFFF02u) == 6u ? 0xA0 : 0x70;
    sor1_w16(player + 0x14u, clamp(sor1_r16(player + 0x14u), 2, front));
}

/* The first free object of `count`, `step` bytes apart from `at`; false and the
 * address after them when there is none. */
static bool free_from(uint32_t at, uint32_t count, uint32_t step, uint32_t *object) {
    for (*object = at; count != 0u; count--, *object += step) {
        if (sor1_r8(*object) == 0u) return true;
    }
    return false;
}

/* @routine $007EA8 */
bool sor1_free_c900(uint32_t *object) { return free_from(0xFFC900u, 8u, 0x80u, object); }
/* @routine $007EBE */
bool sor1_free_d100(uint32_t *object) { return free_from(0xFFD100u, 18u, 0x80u, object); }
/* @routine $007ED4
 * Downwards. */
bool sor1_free_d980(uint32_t *object) { return free_from(0xFFD980u, 18u, 0u - 0x80u, object); }

/* @routine $010D2E
 * Start (bit 7 of the pads) pauses and goes on, or ends a demonstration ($FFFF2A) with
 * a fade. True while the game must hold. */
bool sor1_pause(void) {
    if (sor1_r8(0xFFF002u) == 0u) {
        const uint8_t playing = sor1_r8(0xFFFF18u);
        bool start = false;
        if ((playing & 1u) != 0u) {
            sor1_w8(0xFFFA47u, sor1_r8(0xFFFA47u) | sor1_r8(0xFFFC05u));
            start = (sor1_r8(0xFFFA47u) & 0x80u) != 0u;
        }
        if (!start && (playing & 2u) != 0u) {
            sor1_w8(0xFFFA48u, sor1_r8(0xFFFA48u) | sor1_r8(0xFFFC09u));
            start = (sor1_r8(0xFFFA48u) & 0x80u) != 0u;
        }
        if (start && sor1_r8(0xFFFF2Au) != 0u) {
            if (sor1_r8(0xFFFA71u) != 0u) return true;
            sor1_w8(0xFFFF2Au, sor1_r8(0xFFFF2Au) | 0x80u);
            sor1_w8(0xFFFA71u, 1u);
            sor1_w16(0xFFFB0Cu, 0x40u);
            return true;
        }
        if (start) {
            sor1_w8(0xFFFA46u, sor1_r8(0xFFFA46u) != 0u ? 0u : 3u);
            sor1_w8(0xFFF00Au, 0xBDu);
        }
        sor1_w8(0xFFFA47u, 0u);
        sor1_w8(0xFFFA48u, 0u);
    }
    return sor1_r8(0xFFFA46u) != 0u;
}

/* @routine $011210
 * A step of the stage's colour cycles (sor1_cycles_start()). In stage 8, steps 0, 2
 * and 5 wait until the camera is back at the places of the table at $0112B8; step 7, the
 * fourth, never goes on: only three waits can end ($011292). */
void sor1_cycles_step(void) {
    for (uint32_t record = 0xFFEE00u; sor1_r16(record) != 0u; record += 14u) {
        const uint16_t at = sor1_r16(record + 6u);
        if (sor1_r16(0xFFFF02u) == 7u && at != 1u && at != 3u && at != 4u && at != 6u) {
            const uint16_t passed = sor1_r16(0xFFFB2Eu);
            if (passed >= 3u) continue;
            if (sor1_be16(sor1_data(0x0112B8u + passed * 2u, 2u)) < sor1_r16(0xFFE002u)) continue;
            sor1_w16(0xFFFB2Eu, (uint16_t)(passed + 1u));
        } else {
            const uint16_t left = (uint16_t)(sor1_r16(record + 2u) - 1u);
            sor1_w16(record + 2u, left);
            if (left != 0u) continue;
        }
        sor1_w8(0xFFFA01u, 1u);
        sor1_w16(record + 2u, sor1_r16(record + 4u));
        uint16_t step = (uint16_t)(at + 1u);
        if (step >= sor1_r16(record + 8u)) step = 0u;
        sor1_w16(record + 6u, step);
        const uint32_t count = sor1_r16(record + 12u);
        uint32_t from = 0xFF0000u + sor1_r16(record + 10u) + (uint32_t)(int32_t)(int16_t)(uint16_t)(count * 4u * step);
        for (uint32_t i = 0; i < count; i++, from += 4u) sor1_w16(0xFFF400u + sor1_r16(from), sor1_r16(from + 2u));
    }
}

/* @routine $0112F2
 * The sounds of a stage's background: stage 3's sea, a few times, and stage 5's
 * ship. */
void sor1_stage_sounds(void) {
    const uint16_t stage = sor1_r16(0xFFFF02u);
    if (stage == 2u) {
        if (sor1_r8(0xFFFA55u) == 0u) return;
        const uint8_t left = (uint8_t)(sor1_r8(0xFFFB50u) - 1u);
        sor1_w8(0xFFFB50u, left);
        if (left != 0u) return;
        sor1_w8(0xFFFB50u, sor1_r8(0xFFFB51u));
        sor1_w8(0xFFFA55u, sor1_r8(0xFFFA55u) - 1u);
        sor1_sound_queue(0xC3u);
    } else if (stage == 4u) {
        const uint16_t left = (uint16_t)(sor1_r16(0xFFFB50u) - 1u);
        sor1_w16(0xFFFB50u, left != 0u ? left : 0x0300u);
        if (left == 0u) sor1_sound_queue(0xCCu);
    }
}

/* @routine $011A36
 * Count a demonstration's time ($FFFB52) down; at 0 begin the fade that ends it. */
void sor1_demo_time(void) {
    if (sor1_r8(0xFFFF2Au) == 0u) return;
    const uint16_t left = (uint16_t)(sor1_r16(0xFFFB52u) - 1u);
    sor1_w16(0xFFFB52u, left);
    if (left != 0u) return;
    sor1_w16(0xFFFB0Cu, 0x40u);
    sor1_w8(0xFFFA71u, 1u);
}

/* @routine $006A9E
 * The first tile (D1) of the pick-ups, with a palette (D0) of 0. */
uint16_t sor1_pickup_tile(void) { return 0x06E0u; }

/* @routine $006AA6
 * The stage's flags for an object (+1), from the table at $006AB4. */
void sor1_stage_flags(uint32_t object) {
    sor1_w8(object + 1u, sor1_r8(object + 1u) | sor1_data(0x006AB4u + sor1_r16(0xFFFF02u), 1u)[0]);
}

/* @routine $017FC2
 * Prepare the next DMA of the two players' patterns ($0181BC sends it), from the
 * records at $018018; after the last, stop. */
void sor1_dma_next(void) {
    if (sor1_r8(0xFFFA5Au) == 0u) return;
    const uint16_t at = sor1_r16(0xFFFB54u);
    if (at >= 0x1A4u) {
        sor1_w8(0xFFFA5Au, 0u);
        sor1_w16(0xFFFB54u, 0u);
        return;
    }
    sor1_w16(0xFFFB54u, (uint16_t)(at + 10u));
    const uint8_t *record = sor1_data(0x018018u + at, 10u);
    const uint8_t *source = sor1_data((at < 0x168u ? 0x01A160u : 0x01A53Eu) + sor1_be16(record) * 6u, 6u);
    sor1_w32(0xFFFB64u, sor1_be32(source));
    sor1_w16(0xFFFB68u, sor1_be16(source + 4));
    sor1_w32(0xFFFB6Au, sor1_be32(record + 2));
    sor1_w32(0xFFFB6Eu, sor1_be32(record + 6));
}

static uint16_t add_signed(uint16_t v, uint8_t byte) { return (uint16_t)(v + (uint32_t)(int32_t)(int8_t)byte); }

/* @routine $004192
 * Box `box` of the table `boxes` about an object, as six words at `to`: X from and to,
 * depth from and to (a pair of the table `depths`), height from and to. */
void sor1_box(uint32_t object, uint32_t to, uint32_t boxes, uint32_t depths, uint16_t box) {
    const uint8_t *size = sor1_data(boxes + (uint32_t)(int32_t)(int16_t)(uint16_t)(box * 5u), 5u);
    const uint8_t *depth = sor1_data(depths + size[2] * 2u, 2u);
    uint16_t v = add_signed(sor1_r16(object + 0x10u), size[0]);
    sor1_w16(to, v);
    sor1_w16(to + 2u, add_signed(v, size[1]));
    v = add_signed(sor1_r16(object + 0x14u), depth[0]);
    sor1_w16(to + 4u, v);
    sor1_w16(to + 6u, add_signed(v, depth[1]));
    v = add_signed(sor1_r16(object + 0x18u), size[3]);
    sor1_w16(to + 8u, v);
    sor1_w16(to + 10u, add_signed(v, size[4]));
}

/* @routine $01953A
 * Queue a column of blocks for sor1_cells_send(): its place, its rows of cells, and
 * the blocks named in the map at `map`. `last` is where the last block's number is
 * ($F for a plane whose +$42 is 2). Returns the end of the queue. */
uint32_t sor1_column_add(uint32_t queue, uint16_t place, uint32_t plane, uint32_t map, uint32_t last) {
    const uint32_t blocks = sor1_r16(plane + 0x42u) == 2u ? 0x0Fu : sor1_be16(sor1_data(last, 2u));
    const uint32_t art = sor1_r32(plane + 0x32u), width = (uint32_t)(int32_t)(int16_t)sor1_r16(plane + 0x2Eu);
    sor1_w16(queue, place);
    sor1_w16(queue + 2u, (uint16_t)(blocks * 2u + 1u));
    queue += 4u;
    for (uint32_t i = 0; i <= blocks; i++, map += width, queue += 8u) {
        const uint8_t *cells = sor1_data(art + sor1_data(map, 1u)[0] * 8u, 8u);
        sor1_w32(queue, sor1_be32(cells));
        sor1_w32(queue + 4u, sor1_be32(cells + 4));
    }
    return queue;
}

/* @routine $00B228
 * Stop an object. */
void sor1_stop(uint32_t object) {
    for (uint32_t i = 0; i < 12u; i += 4u) sor1_w32(object + 0x1Cu + i, 0u);
}

/* @routine $0095E8
 * Take an object off the list of five at $FFFB24, counted at $FFFB22. */
void sor1_list_leave(uint32_t object) {
    for (uint32_t at = 0xFFFB24u; at < 0xFFFB2Eu; at += 2u) {
        if (sor1_r16(at) == (object & 0xFFFFu)) {
            sor1_w16(at, 0u);
            sor1_w16(0xFFFB22u, (uint16_t)(sor1_r16(0xFFFB22u) - 1u));
            return;
        }
    }
}
