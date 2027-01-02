/* The cartridge's unpackers and the queue of tiles for play. The packs hold every stream
 * unpacked, so these copy, a piece of at most PIECE bytes at a time. */
#include <string.h>

#include "sor3_b001.h"

enum {
    STREAM = 0xFFF490,    /* the queue: a stream's address (4) and its VRAM address (2) */
    TILES_LEFT = 0xFFF4E8,
    TILES_NOW = 0xFFF4EA, /* of the five a VBlank */
    TILE = 32,
    PIECE = 2048,
    CODES = 0xFFF800,     /* a word for each 8 bits that a stream's next code can begin with */
};

/* The original unpacks a stream's code table here first. Nothing in C needs it, but bosses count
 * on from what the last stream left ($01A1BA). A word that no code begins stays as it was. */
static void code_table(uint32_t src) {
    const uint8_t *from = sor3_stream_table(src);
    uint32_t pixel = 0u;
    for (uint32_t row = *from++; row != 0xFFu; row = *from++) {
        if (row >= 0x80u) { /* the pixel of the rows that follow */
            pixel = row & 0xFu;
            continue;
        }
        const uint32_t bits = row & 0xFu;
        const uint16_t cell = (uint16_t)(bits << 8 | (row & 0x70u) | pixel);
        uint32_t to = CODES + ((uint32_t)*from++ << (9u - bits));
        for (uint32_t n = 1u << (8u - bits); n != 0u; n--, to += 2u) sor3_w16(to, cell);
    }
}

/* @routine $001452
 * @inside $00149C
 * @inside $0014DE
 * @inside $001514
 * @inside $00151E
 * @inside $001540
 * A Nemesis stream's tiles to the VDP, at the address set before. */
void sor3_nemesis_vdp(uint32_t src) {
    const uint32_t size = sor3_stream_size(src);
    code_table(src);
    for (uint32_t at = 0u; at < size; at += PIECE) {
        const uint32_t n = size - at < PIECE ? size - at : PIECE;
        sor3_dev_tiles(sor3_stream(src, at, n), n);
    }
}

/* @routine $001464
 * @inside $00152A
 * @inside $001534
 * A Nemesis stream's tiles to work RAM. */
void sor3_nemesis(uint32_t src, uint32_t dst) {
    const uint32_t size = sor3_stream_size(src);
    code_table(src);
    for (uint32_t at = 0u; at < size; at += PIECE) {
        const uint32_t n = size - at < PIECE ? size - at : PIECE;
        memcpy(&g_wram[(dst + at) & 0xFFFFu], sor3_stream(src, at, n), n);
    }
}

/* @routine $001592
 * @inside $001650
 * @inside $001700
 * An Enigma map to work RAM, with `add` added to each word. The original sets a cell's flip
 * and palette bits $8000, $1000 and $0800 by OR in `add`, so a word that has one of them from
 * both sides comes out otherwise; no map of a recorded route does. */
void sor3_enigma(uint32_t src, uint32_t dst, uint16_t add) {
    const uint32_t size = sor3_stream_size(src);
    for (uint32_t at = 0u; at < size; at += PIECE) {
        const uint32_t n = size - at < PIECE ? size - at : PIECE;
        const uint8_t *const from = sor3_stream(src, at, n);
        for (uint32_t i = 0u; i < n; i += 2u) {
            const uint16_t cell = sor3_be16(from + i);
#if defined(SOR3_CHECKED)
            if ((cell & add & 0x9800u) != 0u) sor3_stop(SOR3_STOP_STREAM, src, add);
#endif
            sor3_w16(dst + at + i, (uint16_t)(cell + add));
        }
    }
}

/* Lists of streams for the queue: offsets from the table, then a count less one and the entries. */
SOR3_ADDR(k_queue_lists, 0x00192E, 0x002900, 0x00192E);

/* @routine $001710
 * Put a list of streams at the end of the queue. */
void sor3_queue_add(uint16_t list) {
    const uint32_t table = SOR3_ED(k_queue_lists);
    uint32_t from = table + (uint32_t)(int16_t)sor3_be16(sor3_data(table + (uint32_t)(int16_t)(uint16_t)(list * 2u), 2u));
    uint32_t to = STREAM;
    while (sor3_r32(to) != 0u) to += 6u;
    int32_t n = (int16_t)sor3_be16(sor3_data(from, 2u));
    for (from += 2u; n >= 0; n--, from += 6u, to += 6u) {
        const uint8_t *const entry = sor3_data(from, 6u);
        sor3_w32(to, sor3_be32(entry));
        sor3_w16(to + 4u, sor3_be16(entry + 4));
    }
}

/* @routine $001776
 * Start the first queued stream, if none runs. Its address stays in the queue while it runs
 * (the original moves it along the packed bytes). */
void sor3_queue_start(void) {
    if (sor3_r32(STREAM) == 0u || sor3_r16(TILES_LEFT) != 0u) return;
    sor3_w16(TILES_LEFT, (uint16_t)(sor3_stream_size(sor3_r32(STREAM)) / TILE));
    code_table(sor3_r32(STREAM));
}

/* @routine $0017CC
 * Send the next tiles of the running stream, at most five; after its last, move the queue up. */
void sor3_queue_send(void) {
    const uint32_t left = sor3_r16(TILES_LEFT);
    if (left == 0u) return;
    const uint32_t src = sor3_r32(STREAM);
    const uint32_t vram = sor3_r16(STREAM + 4);
    sor3_dev_write(SOR3_VDP_CTRL, (0x4000u | (vram & 0x3FFFu)) << 16 | vram >> 14, 4u);
    const uint32_t now = left < 5u ? left : 5u;
    sor3_dev_tiles(sor3_stream(src, sor3_stream_size(src) - left * TILE, now * TILE), now * TILE);
    sor3_w16(TILES_LEFT, (uint16_t)(left - now));
    if (left != now) {
        sor3_w16(TILES_NOW, 0u);
        sor3_w16(STREAM + 4, (uint16_t)(vram + 5u * TILE));
        return;
    }
    sor3_w16(TILES_NOW, (uint16_t)(6u - now));
    for (uint32_t at = STREAM; at < STREAM + 48u; at += 4u) sor3_w32(at, sor3_r32(at + 6u));
}

/* @routine $030F5A
 * Set the VDP to write VRAM at a byte address. Returns the VDP's command. */
uint32_t sor3_vram_at(uint16_t vram) {
    const uint32_t command = (0x4000u | (vram & 0x3FFFu)) << 16 | (uint32_t)vram >> 14;
    sor3_dev_write(SOR3_VDP_CTRL, command, 4u);
    return command;
}

/* @routine $030F58
 * Set the VDP to write VRAM at a tile. */
void sor3_vram_tile(uint16_t tile) { (void)sor3_vram_at((uint16_t)(tile << 5)); }

/* @routine $030E42
 * A list of tile sets to the VDP: a count less one, then each one's tile and stream. Returns
 * the address after the list. */
uint32_t sor3_tiles_list(uint32_t list) {
    uint32_t n = sor3_be16(sor3_data(list, 2u)) + 1u;
    for (list += 2u; n != 0u; n--, list += 8u) {
        const uint8_t *const entry = sor3_data(list, 8u);
        const uint32_t src = sor3_be32(entry + 4);
        sor3_vram_tile(sor3_be16(entry + 2));
        sor3_nemesis_vdp(src);
    }
    return list;
}

/* @routine $030E5C
 * A list of maps to work RAM: a count less one, then for each one where to, its stream and
 * what to add. Returns the address after the list. */
uint32_t sor3_maps_list(uint32_t list) {
    uint32_t n = sor3_be16(sor3_data(list, 2u)) + 1u;
    for (list += 2u; n != 0u; n--, list += 10u) {
        const uint8_t *const entry = sor3_data(list, 10u);
        sor3_enigma(sor3_be32(entry + 4), sor3_be32(entry), sor3_be16(entry + 8));
    }
    return list;
}

/* @routine $0004B4
 * With a pad of six buttons, bit 7 of the held and of the new buttons is the button for the
 * special attack: both of $0880 at once, new when one of them is. */
void sor3_pad6_modes(uint32_t pad, uint32_t record) {
    enum { BOTH = 0x0880 };
    if (sor3_r8(record) != 3u) return;
    sor3_w8(pad, sor3_r8(pad) & 0x7Fu);
    sor3_w8(pad + 1u, sor3_r8(pad + 1u) & 0x7Fu);
    if (sor3_r8(0xFFFB13) == 0u) sor3_w16(pad, 0u);
    const uint32_t held = sor3_r16(record + 2u);
    const uint32_t fresh = sor3_r16(record + 4u) & BOTH;
    if ((held & BOTH) == BOTH) sor3_w8(pad, sor3_r8(pad) | 0x80u);
    if (fresh != 0u && ((fresh | held) & BOTH) == BOTH) sor3_w8(pad + 1u, sor3_r8(pad + 1u) | 0x80u);
}
