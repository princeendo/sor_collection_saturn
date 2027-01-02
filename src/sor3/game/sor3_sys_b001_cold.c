/* Set-up of the VDP and of the tile sets that several screens share. */
#include "sor3_b001.h"

SOR3_COLD_CODE

/* Per set the VDP's command and the stream: 8 bytes, the first for set 1. */
SOR3_ADDR(k_tile_sets, 0x0012C2, 0x0022AC, 0x0012C2);

/* @routine $00129A
 * Up to four tile sets to the VDP: a number in each byte of `sets`, the low one first; 0 none. */
void sor3_tile_sets(uint32_t sets) {
    for (unsigned i = 0u; i < 4u; i++, sets >>= 8) {
        const uint32_t set = sets & 0xFFu;
        if (set == 0u) continue;
        const uint8_t *const entry = sor3_data(SOR3_ED(k_tile_sets) + (set - 1u) * 8u, 8u);
        const uint32_t src = sor3_be32(entry + 4);
        sor3_dev_write(SOR3_VDP_CTRL, sor3_be32(entry), 4u);
        sor3_nemesis_vdp(src);
    }
}

SOR3_ADDR(k_logo_palette, 0x00090E, 0x000740, 0x00090E);

/* @routine $0008E4
 * The first palette line of the screen before the title. */
void sor3_logo_palette(void) {
    sor3_dev_write(SOR3_VDP_CTRL, 0xC0000000u, 4u);
    sor3_dev_cells(sor3_data(SOR3_ED(k_logo_palette), 32u), 16u);
}

/* @routine $000B18
 * The line interrupt: a new vertical scroll for the lines below, once. */
void sor3_hblank(void) {
    if (sor3_r8(0xFFF527) == 0u) return;
    sor3_w8(0xFFF527, 0u);
    sor3_dev_write(SOR3_VDP_CTRL, 0x40000010u, 4u);
    sor3_dev_write(SOR3_VDP_DATA, sor3_r32(0xFFF698), 4u);
}

/* The mode words, for NTSC and PAL, and after them the registers' first values. */
SOR3_ADDR(k_vdp_modes, 0x000B74, 0x001E1C, 0x000B74);

/* @routine $000B42
 * The VDP's 19 registers, and the two words of register 1 (screen off and on) for this console. */
void sor3_vdp_registers(void) {
    const uint8_t *const first = sor3_data(SOR3_ED(k_vdp_modes), 8u + 19u);
    for (uint32_t i = 0u; i < 19u; i++) sor3_dev_write(SOR3_VDP_CTRL, 0x8000u + (i << 8) + first[8u + i], 2u);
    const bool pal = (sor3_dev_read(0xA10001u, 1u) & 0x40u) != 0u;
    sor3_w32(0xFFFF04, sor3_be32(first + (pal ? 4 : 0)));
}

/* @routine $000BDE
 * Vertical scroll 0 for both planes. */
void sor3_vscroll_zero(void) {
    sor3_dev_write(SOR3_VDP_CTRL, 0x74000003u, 4u);
    sor3_dev_write(SOR3_VDP_DATA, 0u, 4u);
}
