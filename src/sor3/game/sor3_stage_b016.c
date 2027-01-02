/* Pieces of the stages: the palette's fades, the queue of DMAs, maps of 32 cells a line. */
#include <string.h>

#include "sor3_b016.h"

enum { PALETTE = 0xFFFA00, KEPT = 0xFFFA80, FULL = 0x40, CAMERA_X = 0xFFF710 };
enum { QUEUE = 0xFF8900, QUEUE_END = 0xFF88A0, VDP = 0xC00004, Z80_BUS = 0xA11100, MAP_LINE = 0x40 };

/* One way from an object to another, without its sign. */
static uint16_t apart(uint16_t way) { return way >= 0x8000u ? (uint16_t)(0u - way) : way; }

/* @routine $02FD0C
 * How far two objects are apart, across and into the picture added up. `way` as in sor3_seen_t. */
uint16_t sor3_distance(uint32_t object, uint32_t other, uint16_t *way) {
    const uint16_t x = (uint16_t)(sor3_r16(other + 0x40u) - sor3_r16(object + 0x40u));
    const uint16_t y = (uint16_t)(sor3_r16(other + 0x44u) - sor3_r16(object + 0x44u));
    const uint32_t ways = (uint32_t)sor3_r16(other + 0x0Eu) ^ sor3_r16(object + 0x0Eu);
    *way = (uint16_t)((ways & 1u) << 2 | (y < 0x8000u) << 1 | (x < 0x8000u));
    return (uint16_t)(apart(x) + apart(y));
}

/* @routine $030666
 * When the time (+$D0) is over, run for the side of the picture that is farther. */
void sor3_wait_then_turn(uint32_t object) {
    const uint16_t left = (uint16_t)(sor3_r16(object + 0xD0u) - 1u);
    sor3_w16(object + 0xD0u, left);
    if ((left & 0x8000u) == 0u) return;
    sor3_w16(object, 0x2Au);
    const bool right = (int32_t)(sor3_r32(object + 0x40u) - sor3_r32(CAMERA_X)) < 0xA0 << 16;
    sor3_w16(object + 0x0Eu, right ? 0x37u : 0x36u);
    sor3_w32(object + 0x48u, right ? 0x28000u : 0u - 0x28000u);
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) & 0x7Fu);
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) & 0xF7u);
    sor3_w8(0xFFF508, 1u);
}

/* @routine $030752 */
void sor3_look_way(uint32_t object, uint32_t right) {
    sor3_w16(object + 0x0Eu, (uint16_t)((sor3_r16(object + 0x0Eu) & 0xFFFEu) | (right & 1u)));
}

/* @routine $030764
 * A random number from the object's own row of them (+$A0). */
uint8_t sor3_object_random(uint32_t object) {
    const uint16_t next = (uint16_t)(sor3_r16(object + 0xA0u) * 5u + 14097u);
    sor3_w16(object + 0xA0u, next);
    return (uint8_t)(next >> 8);
}

SOR3_ADDR(k_own_bytes, 0x030B1A, 0x031DDE, 0x030B1A);

/* @routine $030B06
 * Eight bytes of its own for an object (+$74), and where they are (+$7C). */
void sor3_give_boxes(uint32_t object) {
    const uint8_t *const bytes = sor3_data(SOR3_ED(k_own_bytes), 8u);
    sor3_w16(object + 0x7Cu, (uint16_t)(object + 0x74u));
    sor3_w32(object + 0x74u, sor3_be32(bytes));
    sor3_w32(object + 0x78u, sor3_be32(bytes + 4));
}

/* What the next two have in common. */
static void start(uint32_t object, uint16_t state) {
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) | 4u);
    sor3_w16(object + 0x30u, 0x50u);
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) | 0x80u);
    sor3_w16(object + 0x0Au, 0x832Eu);
    sor3_w16(object + 0x5Cu, 0u);
    sor3_w16(object, state);
}

/* @routine $030BD0 */
void sor3_start_30bd0(uint32_t object) {
    start(object, 6u);
    sor3_w16(object + 0x0Eu, 0x14u);
    sor3_w16(object + 0x6Cu, 0x1F1Fu);
}

/* An entry for each number in +$7E: the frame, the energy twice. */
SOR3_ADDR(k_starts, 0x030C50, 0x031F14, 0x030C50);

/* @routine $030C06 */
void sor3_start_30c06(uint32_t object) {
    start(object, 4u);
    sor3_w16(object + 0x78u, 0u);
    sor3_w8(object + 0x1Fu, 0x3Fu);
    const uint8_t *const entry = sor3_data(SOR3_ED(k_starts) + 4u * (sor3_r8(object + 0x7Eu) & 3u), 4u);
    sor3_w16(object + 0x0Eu, sor3_be16(entry));
    sor3_w8(object + 0x6Cu, entry[2]);
    sor3_w8(object + 0x6Du, entry[3]);
}

/* @routine $0311C0
 * Put a DMA in the queue for the next picture: `size` bytes to the VDP's address `to`. An entry is
 * the seven words that the VDP gets. */
void sor3_dma_queue(uint32_t from, uint16_t size, uint16_t to) {
    const uint32_t at = sor3_r32(QUEUE_END);
    from >>= 1;
    size >>= 1;
    sor3_w16(at, (uint16_t)(0x9300u | (size & 0xFFu)));
    sor3_w16(at + 2u, (uint16_t)(0x9400u | size >> 8));
    sor3_w16(at + 4u, (uint16_t)(0x9500u | (from & 0xFFu)));
    sor3_w16(at + 6u, (uint16_t)(0x9600u | (from >> 8 & 0xFFu)));
    sor3_w16(at + 8u, (uint16_t)(0x9700u | from >> 16));
    sor3_w16(at + 10u, (uint16_t)(0x4000u | (to & 0x3FFFu)));
    sor3_w16(at + 12u, (uint16_t)(0x80u | to >> 14));
    sor3_w32(QUEUE_END, at + 14u);
}

/* @routine $031222
 * Send the queue's DMAs and empty it. An entry starts with a longword that is not 0. */
void sor3_dma_flush(void) {
    sor3_dev_write(Z80_BUS, 0x100u, 2u);
    uint32_t at = QUEUE;
    for (uint32_t first; (first = sor3_r32(at)) != 0u; at += 14u) {
        sor3_dev_write(VDP, first, 4u);
        sor3_w32(at, 0u);
        sor3_dev_write(VDP, sor3_r32(at + 4u), 4u);
        sor3_dev_write(VDP, sor3_r32(at + 8u), 4u);
        sor3_dev_write(VDP, sor3_r16(at + 12u), 2u);
    }
    sor3_dev_write(Z80_BUS, 0u, 2u);
    sor3_w32(QUEUE_END, QUEUE);
}

/* @routine $031386
 * Keep the palette, and blank it. */
void sor3_palette_keep(void) {
    for (uint32_t i = 0u; i < 0x80u; i += 4u) {
        sor3_w32(KEPT + i, sor3_r32(PALETTE + i));
        sor3_w32(PALETTE + i, 0u);
    }
}

/* @routine $0313A2
 * The kept palette at a brightness of `amount` of 64. From 64 on it gets darker again, by what
 * `amount` is over `from`; 64 stays if `from` is 0. Returns the brightness. */
uint16_t sor3_fade(uint16_t amount, uint16_t from) {
    if (amount >= FULL) {
        if (from == 0u || from >= amount) {
            amount = FULL;
        } else {
            amount = (uint16_t)(FULL - (amount - from));
            if (amount > FULL) amount = 0u;
        }
    }
    for (uint32_t i = 0u; i < 0x80u; i += 2u) {
        const uint16_t colour = sor3_r16(KEPT + i);
        uint32_t out = 0u;
        for (int shift = 8; shift >= 0; shift -= 4) {
            out = out << 4 | ((uint32_t)(colour >> shift) & 0x0Fu) * amount >> 6;
        }
        sor3_w16(PALETTE + i, amount == FULL ? colour : (uint16_t)out);
    }
    return amount;
}

/* @routine $031408
 * Put the colours back that do not fade: a bit each at $FF88CC, the first the top one. */
void sor3_fade_keep(uint16_t amount) {
    if (amount != FULL) {
        uint32_t mask = sor3_r32(0xFF88CC);
        for (uint32_t i = 0u; i < 64u; i++, mask <<= 1) {
            if (i == 32u) mask = sor3_r32(0xFF88D0);
            if ((mask & 0x80000000u) != 0u) sor3_w16(PALETTE + 2u * i, sor3_r16(KEPT + 2u * i));
        }
    }
    sor3_w8(0xFFF500, 1u);
}

/* @routine $03143A */
void sor3_palette_copy(void) { memcpy(&g_wram[KEPT & 0xFFFF], &g_wram[PALETTE & 0xFFFF], 0x80u); }

/* One of a colour's three numbers, mixed with white. `white` is the white's part. */
static uint16_t mix(uint32_t part, uint16_t keep, uint16_t white) {
    return (uint16_t)(part * keep + white) >> 6;
}

/* @routine $0314BC
 * The kept palette, `amount` of 64 of it white. */
void sor3_fade_white(uint16_t amount) {
    const uint16_t white = (uint16_t)(amount * 14u);
    const uint16_t keep = (uint16_t)(FULL - amount);
    for (uint32_t i = 0u; i < 0x80u; i += 2u) {
        const uint16_t colour = sor3_r16(KEPT + i);
        const uint32_t blue = mix(colour >> 8, keep, white);
        const uint32_t green = mix(colour >> 4 & 0x0Eu, keep, white);
        const uint32_t red = mix(colour & 0x0Eu, keep, white);
        sor3_w16(PALETTE + i, (uint16_t)(blue << 8 | green << 4 | red));
    }
    sor3_w8(0xFFF500, 1u);
}

/* @routine $031AA2
 * The first longword of 32 lines for all of them, 32 bytes a line. */
void sor3_rows_same(void) {
    const uint32_t first = sor3_r32(0xFF8E00);
    for (uint32_t at = 0xFF8E00; at < 0xFF9200; at += 0x20u) sor3_w32(at, first);
}

/* @routine $031AD8 */
void sor3_columns_same(void) {
    const uint32_t first = sor3_r32(0xFF8E00);
    for (uint32_t at = 0xFF8E00; at < 0xFF9200; at += 4u) sor3_w32(at, first);
}

/* @routine $031B32
 * A block of cells to a map in work RAM: `add` to each cell's tile, `flags` for its upper bits. */
void sor3_map_block(uint32_t from, uint32_t to, uint16_t add, uint16_t width, uint16_t height,
                    uint16_t flags) {
    const uint32_t cells = width + 1u;
    for (uint32_t y = 0u; y <= height; y++) {
        const uint8_t *const line = sor3_data(from + y * 2u * cells, 2u * cells);
        for (uint32_t x = 0u; x < cells; x++) {
            const uint32_t cell = (sor3_be16(line + 2u * x) & 0x1FFFu) | flags;
            sor3_w16(to + y * MAP_LINE + 2u * x, (uint16_t)(cell + add));
        }
    }
}

/* @routine $031C54
 * 32 by 32 cells seen in a mirror. */
void sor3_map_mirror(uint32_t from, uint32_t to) {
    for (uint32_t at = 0u; at < 0x800u; at += 2u) {
        sor3_w16(to + at, sor3_r16(from + (at ^ 0x3Eu)) ^ 0x0800u);
    }
}

/* @routine $031C7E
 * Give the cells of whole maps (32 by 32) other palette lines. The list: how many maps less 1, and for
 * each its address and the upper bits for the cells that have line 0, 1, 2 and 3. */
void sor3_map_lines(uint32_t list) {
    const uint32_t maps = sor3_be16(sor3_data(list, 2u)) + 1u;
    for (uint32_t n = 0u; n < maps; n++) {
        const uint8_t *const entry = sor3_data(list + 2u + 12u * n, 12u);
        const uint32_t map = sor3_be32(entry);
        for (uint32_t at = map; at < map + 0x800u; at += 2u) {
            const uint16_t cell = sor3_r16(at);
            sor3_w16(at, (uint16_t)((cell & 0x9FFFu) | sor3_be16(entry + 4u + 2u * (cell >> 13 & 3u))));
        }
    }
}
