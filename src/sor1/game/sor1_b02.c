/* Batch 2: queued cells, the players' cell DMAs, palette fades, copies and free objects. */
#include "sor1_game.h"

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004, Z80_BUSREQ = 0xA11100 };

static void vram_cells(uint32_t place, uint32_t cells) {
    sor1_dev_write(VDP_CTRL, place, 2u);
    sor1_dev_write(VDP_CTRL, 0x0003u, 2u);
    sor1_dev_write(VDP_DATA, sor1_r32(cells), 4u);
}

/* @routine $019800
 * Send two queues of plane cells, and empty them. An entry is the VRAM place, a
 * count less one, then the cells; a place of 0 ends the queue. `rows` holds pairs
 * of cells for places going down a column. `blocks` holds a top pair for each two
 * columns, and the pairs below them $80 bytes on, where the next entry follows. */
void sor1_cells_send(uint32_t rows, uint32_t blocks) {
    uint16_t place;
    while ((place = sor1_r16(rows)) != 0u) {
        sor1_w16(rows, 0u);
        uint32_t left = sor1_r16(rows + 2u) + 1u;
        for (rows += 4u; left != 0u; left--, rows += 4u) {
            vram_cells(place, rows);
            place = (uint16_t)(place + 0x80u) & 0xEFFFu;
        }
    }
    while ((place = sor1_r16(blocks)) != 0u) {
        sor1_w16(blocks, 0u);
        uint32_t left = sor1_r16(blocks + 2u);
        if (left == 0u) return;
        blocks += 4u;
        uint32_t below = blocks + 0x80u;
        for (left++; left != 0u; left--, blocks += 4u, below += 4u) {
            vram_cells(place, blocks);
            vram_cells((uint16_t)(place + 0x80u), below);
            place = (uint16_t)(place + 4u) & 0xFF7Fu;
        }
        blocks = below;
    }
}

/* One DMA from the six-byte entry at `entry`: the source registers, then the VRAM
 * command, whose second word must come from work RAM. */
static void cells_dma(uint32_t length, uint32_t entry, uint32_t command) {
    const uint8_t *source = sor1_data(entry, 6u);
    sor1_dev_write(Z80_BUSREQ, 0x0100u, 2u);
    sor1_dev_write(VDP_CTRL, length, 4u);
    sor1_dev_write(VDP_CTRL, sor1_be32(source), 4u);
    sor1_dev_write(VDP_CTRL, sor1_be16(source + 4), 2u);
    sor1_w32(0xFFFC00u, command);
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFC00u), 2u);
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFC02u), 2u);
    sor1_dev_write(Z80_BUSREQ, 0x0000u, 2u);
}

/* @routine $01A0D6
 * If a player's frame changed (+$51), send its cells: the body's (+$52, to
 * `body`) and the second part's (+$53, to `part`); 0 is none. */
void sor1_player_cells(uint32_t player, uint32_t body, uint32_t part) {
    if (sor1_r8(player + 0x51u) == 0u) return;
    sor1_w8(player + 0x51u, 0u);
    uint32_t frame = sor1_r8(player + 0x52u);
    if (frame != 0u) cells_dma(0x93209402u, 0x01A160u + frame * 6u, body);
    frame = sor1_r8(player + 0x53u);
    if (frame != 0u) cells_dma(0x93009402u, 0x01A53Eu + frame * 6u, part);
}

/* @routine $010576
 * One step of the fade to black: take one step off one component of all 64
 * shown colours, red, green and blue in turn, and count $FFFB0C down. The
 * callers test the count, which is returned. */
uint16_t sor1_fade_out(void) {
    sor1_w8(0xFFFA01u, 1u);
    const uint16_t count = sor1_r16(0xFFFB0Cu);
    if ((count & 3u) != 3u) { /* a step of $FFFF: no component */
        const uint8_t *part = sor1_data(0x0105B8u + (count & 3u) * 6u, 6u);
        const uint16_t step = sor1_be16(part), mask = sor1_be16(part + 2), rest = sor1_be16(part + 4);
        for (uint32_t at = 0xFFF400u; at < 0xFFF480u; at += 2u) {
            const uint16_t colour = sor1_r16(at);
            if ((colour & mask) >= step) sor1_w16(at, (uint16_t)((colour & mask) - step) | (colour & rest));
        }
    }
    sor1_w16(0xFFFB0Cu, count - 1u);
    return (uint16_t)(count - 1u);
}

/* @routine $00AE4C
 * Put an object that is in use and shown in the draw list of its depth (+$14,
 * held to 0-$F0): $FFE200, 16 words a depth step of 4, a byte count then the
 * objects. A list of 15 is full. */
void sor1_draw_list_add(uint32_t object) {
    if (sor1_r8(object) == 0u || (sor1_r8(object + 1u) & 1u) != 0u) return;
    int16_t depth = (int16_t)sor1_r16(object + 0x14u);
    if (depth < 0 || depth > 0xF0) {
        depth = depth < 0 ? 0 : 0xF0;
        sor1_w16(object + 0x14u, (uint16_t)depth);
    }
    const uint32_t list = 0xFFE200u + (((uint32_t)depth << 3) & 0xFFE0u);
    if (sor1_r16(list) >= 0x1Eu) return;
    const uint16_t last = (uint16_t)(sor1_r16(list) + 2u);
    sor1_w16(list, last);
    sor1_w16(list + last, (uint16_t)object);
}

/* @routine $0104C6
 * One tile (32 bytes) to the VDP data port; callers go on from A1. */
uint32_t sor1_tile_send(uint32_t tile) {
    const uint8_t *cells = sor1_data(tile, 32u);
    for (uint32_t i = 0; i < 32u; i += 4u) sor1_dev_write(VDP_DATA, sor1_be32(cells + i), 4u);
    return tile + 32u;
}

/* @routine $012B0A
 * The first object of type `type` in group `group` ($012B30), in A1; type 0 is a
 * free one. False (Z clear) and the address after the group when there is none.
 * The original takes the type from D0's high word, the group from its low one. */
bool sor1_object_find(uint32_t group, uint8_t type, uint32_t *object) {
    const uint8_t *row = sor1_data(0x012B30u + group * 4u, 4u);
    *object = 0xFF0000u | sor1_be16(row);
    for (uint32_t left = sor1_be16(row + 2) + 1u; left != 0u; left--, *object += 0x80u) {
        if (sor1_r8(*object) == type) return true;
    }
    return false;
}
