/* Batch 1: VDP set-up, pads, palettes, tile maps and the Kosinski unpacker. */
#include "sor1_game.h"

#include <string.h>

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004, Z80_BUSREQ = 0xA11100 };

/* @routine $007F6C
 * The 19 VDP registers' start values ($007FA4), then the mode register 2 pair
 * at $FFFF46 ($007F9C; the second pair on a PAL console). */
void sor1_vdp_registers(void) {
    const uint8_t *values = sor1_data(0x007FA4u, 19u);
    for (uint32_t reg = 0; reg < 19u; reg++) sor1_dev_write(VDP_CTRL, 0x8000u + (reg << 8) + values[reg], 2u);
    const uint32_t pal = (sor1_r8(0xFFFF44u) & 0x40u) != 0u ? 4u : 0u;
    sor1_w32(0xFFFF46u, sor1_be32(sor1_data(0x007F9Cu + pal, 4u)));
}

/* @routine $008064
 * A tile map block to a VDP plane 64 cells wide: at `map` the write command,
 * the last column, the last row, then the cells row by row. Callers read A1, the
 * address after them. */
uint32_t sor1_tilemap(uint32_t map) {
    const uint8_t *head = sor1_data(map, 8u);
    uint32_t command = sor1_be32(head);
    const uint32_t columns = sor1_be16(head + 4) + 1u, rows = sor1_be16(head + 6) + 1u;
    map += 8u;
    for (uint32_t y = 0; y < rows; y++, command += 0x800000u, map += columns * 2u) {
        const uint8_t *cells = sor1_data(map, columns * 2u);
        sor1_dev_write(VDP_CTRL, command, 4u);
        for (uint32_t x = 0; x < columns; x++) sor1_dev_write(VDP_DATA, sor1_be16(cells + x * 2u), 2u);
    }
    return map;
}

/* @routine $00813C
 * Read the pad at data port `port` into `state`: buttons held (SACBRLDU, 1 is
 * down), newly pressed, and 1 if nothing answers as a pad. In the demo
 * ($FFFF2A) Start is the pad's own and the rest comes from the recording whose
 * address is at `demo`, two bytes a frame. */
void sor1_pad_read(uint32_t port, uint32_t state, uint32_t demo) {
    sor1_dev_write(port, 0x00u, 1u);
    const uint8_t low = (uint8_t)sor1_dev_read(port, 1u);
    sor1_dev_write(port, 0x40u, 1u);
    const uint8_t high = (uint8_t)sor1_dev_read(port, 1u) & 0x3Fu;
    uint8_t held = (uint8_t)~(((low << 2) & 0xC0u) | high);
    uint8_t changed = held ^ sor1_r8(state);
    if (sor1_r8(0xFFFF2Au) != 0u) {
        const uint32_t at = sor1_r32(demo);
        const uint8_t *step = sor1_data(at, 2u);
        held = (held & 0x80u) | step[0];
        changed = (changed & 0x80u) | step[1];
        sor1_w32(demo, at + 2u);
    }
    sor1_w8(state, held);
    sor1_w8(state + 1u, changed & held);
    sor1_w8(state + 2u, low == high);
}

/* @routine $0085A2
 * Unpack the Kosinski stream at `src` to work RAM at `dst`. The packs hold it
 * unpacked, so this copies. Callers read nothing back. */
void sor1_kosinski(uint32_t src, uint32_t dst) {
    uint32_t size, packed;
    const uint8_t *out = sor1_unpacked(src, &size, &packed);
    if (out == 0 || (dst & 0xFFFFu) + size > 0x10000u) {
        (void)sor1_fault(src, 1u);
        return;
    }
    memcpy(&g_wram[dst & 0xFFFFu], out, size);
}

/* @routine $01040A
 * Store `value` in three longwords; the caller reads A1, the address after. */
uint32_t sor1_fill12(uint32_t dst, uint32_t value) {
    for (uint32_t i = 0; i < 12u; i += 4u) sor1_w32(dst + i, value);
    return dst + 12u;
}

/* @routine $010526
 * Forget the pads: everything held, nothing newly pressed. */
void sor1_pads_ignore(void) {
    sor1_w16(0xFFFC04u, 0xFF00u);
    sor1_w16(0xFFFC08u, 0xFF00u);
}

/* $010542, shared with $010534: colours at `src` into the palette buffer
 * `palette`. A word is 0000BBB8GGG4RRRE with the colour's number in the bits a
 * colour does not use: 4 its line's low bit, 8 the high bit, the top four its
 * place in the line; bit 0 set marks the last. Returns the address after it. */
uint32_t sor1_palette_words(uint32_t src, uint32_t palette) {
    sor1_w8(0xFFFA01u, 1u); /* the VBlank handler sends the palette */
    for (;;) {
        const uint16_t w = sor1_be16(sor1_data(src, 2u));
        const uint32_t colour = (uint32_t)(w >> 12) | (w & 0x10u) | (w & 0x100u) >> 3;
        src += 2u;
        sor1_w16(palette + colour * 2u, w & 0x0EEEu);
        if ((w & 1u) != 0u) return src;
    }
}

/* @routine $01053E
 * The same into the shown palette; $010534 reads A6, the address after. */
uint32_t sor1_palette_load(uint32_t src) { return sor1_palette_words(src, 0xFFF400u); }

/* @routine $0181BC
 * If $FFFA5A is set, send the DMA whose VDP commands wait at $FFFB64, with the
 * Z80 off the bus. */
void sor1_dma_waiting(void) {
    if (sor1_r8(0xFFFA5Au) == 0u) return;
    sor1_dev_write(Z80_BUSREQ, 0x0100u, 2u);
    sor1_dev_write(VDP_CTRL, sor1_r32(0xFFFB6Au), 4u);
    sor1_dev_write(VDP_CTRL, sor1_r32(0xFFFB64u), 4u);
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFB68u), 2u);
    sor1_dev_write(VDP_CTRL, sor1_r32(0xFFFB6Eu), 4u);
    sor1_dev_write(Z80_BUSREQ, 0x0000u, 2u);
}
