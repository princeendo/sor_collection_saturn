/* Batch 9: tile map lists, both pads, the scroll and cell sends of a frame, and an
 * object's companion. */
#include "sor1_game.h"

enum { VDP_CTRL = 0xC00004, Z80_BUSREQ = 0xA11100 };

/* @routine $00A5F4
 * Up to four tile maps, one a byte of `list`, the low byte first: a number in the table
 * at $00A616, from 1; 0 is none. Callers read nothing back. */
void sor1_tilemaps(uint32_t list) {
    for (uint32_t i = 0; i < 4u; i++, list >>= 8) {
        const uint32_t map = list & 0xFFu;
        if (map != 0u) (void)sor1_tilemap(sor1_be32(sor1_data(0x00A612u + map * 4u, 4u)));
    }
}

/* @routine $010408
 * Store `value` in four longwords. The caller reads nothing back. */
void sor1_fill16(uint32_t dst, uint32_t value) {
    sor1_w32(dst, value);
    (void)sor1_fill12(dst + 4u, value);
}

/* @routine $00810C
 * Read both pads, with the Z80 off the bus. */
void sor1_pads_read(void) {
    sor1_dev_write(Z80_BUSREQ, 0x0100u, 2u);
    sor1_pad_read(0xA10003u, 0xFFFC04u, 0xFFFF2Cu);
    sor1_pad_read(0xA10005u, 0xFFFC08u, 0xFFFF30u);
    sor1_dev_write(Z80_BUSREQ, 0x0000u, 2u);
}

/* @routine $0125E6
 * Send the tile map waiting at `map`, if there is one, and clear the longword 14 bytes
 * before its end: the command, in a map of three cells. */
void sor1_tilemap_waiting(uint32_t map) {
    if (sor1_r32(map) != 0u) sor1_w32(sor1_tilemap(map) - 14u, 0u);
}

/* One DMA to the horizontal scroll table: a word every `step` bytes. The command's
 * second word must come from work RAM. */
static void scroll_dma(uint32_t step, uint32_t length, uint32_t source, uint32_t command) {
    sor1_dev_write(Z80_BUSREQ, 0x0100u, 2u);
    sor1_dev_write(VDP_CTRL, step, 2u);
    sor1_dev_write(VDP_CTRL, length, 4u);
    sor1_dev_write(VDP_CTRL, 0x9500u, 2u);
    sor1_dev_write(VDP_CTRL, source, 2u);
    sor1_dev_write(VDP_CTRL, 0x977Fu, 2u);
    sor1_w32(0xFFFC00u, command);
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFC00u), 2u);
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFC02u), 2u);
    sor1_dev_write(VDP_CTRL, 0x8F02u, 2u);
    sor1_dev_write(Z80_BUSREQ, 0x0000u, 2u);
}

/* @routine $0196A4
 * Send the planes' horizontal scroll, on even values of $FFE000 (0-11): one word each
 * 8 lines from $FF5000 and $FF5400, or, at 2, 6 and 10 and always in stage 3, one a line
 * from $FF5A00 and $FF5800. Then the queued cells of both planes. */
void sor1_planes_send(void) {
    const uint16_t kind = sor1_r16(0xFFE000u);
    if ((kind & 1u) == 0u) {
        if ((kind & 2u) != 0u || sor1_r16(0xFFFF02u) == 2u) {
            scroll_dma(0x8F04u, 0x93009401u, 0x96ADu, 0x74000083u);
            scroll_dma(0x8F04u, 0x93009401u, 0x96ACu, 0x74020083u);
        } else {
            scroll_dma(0x8F20u, 0x93209400u, 0x96A8u, 0x74000083u);
            scroll_dma(0x8F20u, 0x93209400u, 0x96AAu, 0x74020083u);
        }
    }
    sor1_cells_send(0xFFEC40u, 0xFFEA00u);
    sor1_cells_send(0xFFECE0u, 0xFFEB20u);
}

/* @routine $01A0B4
 * Send the changed cells of both players. */
void sor1_players_cells(void) {
    sor1_player_cells(0xFFB800u, 0x70000082u, 0x74000082u);
    sor1_player_cells(0xFFB880u, 0x78000082u, 0x7C000082u);
}

/* @routine $00B132
 * In mode $16 ($FFFF00), give an object below $FFD100 that is in use a companion of
 * type $4A, once (bit 5 of +1; bit 6 forbids it). It holds the object's address (+$3E)
 * and takes bit 4 of its +1. */
void sor1_companion(uint32_t object) {
    if ((object & 0xFFFFu) >= 0xD100u || sor1_r8(object) == 0u || sor1_r16(0xFFFF00u) != 0x16u) return;
    const uint8_t flags = sor1_r8(object + 1u);
    uint32_t made;
    if ((flags & 0x60u) != 0u || !sor1_free_c900(&made)) return;
    sor1_w8(object + 1u, flags | 0x20u);
    sor1_w16(made + 0x3Eu, (uint16_t)object);
    sor1_w8(made, 0x4Au);
    sor1_w8(made + 1u, sor1_r8(made + 1u) | (flags & 0x10u));
}
