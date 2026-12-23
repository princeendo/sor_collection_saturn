/* Batch 82, cold: the first screen and the select screen. */
#include "sor1_game.h"

SOR1_COLD_CODE

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004 };

/* @routine $008EAC
 * Build mode 0's screen: work RAM up to $FFFD80, tiles, maps and palette; with bit 7 of $FFFF44 set, a
 * cell pair more and colour 1 of its palette; then the Z80's program, and the next mode. */
void sor1_first_screen_start(void) {
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF48u), 2u);
    sor1_vdp_clear();
    for (uint32_t at = 0xFF0000u, i = 0u; i < 507u; i++) at = sor1_fill128(at, 0u);
    sor1_w16(0xFFFF06u, 0u);
    sor1_palette_load(0x07228Au);
    sor1_tiles_unpack(0x0301u);
    sor1_enigma_maps(1u);
    sor1_tilemaps(1u);
    if ((sor1_r8(0xFFFF44u) & 0x80u) != 0u) {
        sor1_dev_write(VDP_CTRL, 0x45B40003u, 4u);
        sor1_dev_write(VDP_DATA, 0x27D427CDu, 4u);
        sor1_w16(0xFFF422u, 0x0EEEu);
    }
    sor1_w16(0xFFFB02u, 0x0028u);
    sor1_w16(0xFFFB0Cu, 0x0040u);
    sor1_w16(0xFFFB00u, 0u);
    sor1_w16(0xFFFB0Au, 0u);
    sor1_z80_load();
    sor1_pads_ignore();
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF46u), 2u);
    sor1_w16(0xFFFF00u, (uint16_t)(sor1_r16(0xFFFF00u) + 2u));
}

/* @routine $00927C
 * Build the select screen, load the Z80's program, then the screen's first frame. */
void sor1_select_mode_start(void) {
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF48u), 2u);
    sor1_vdp_clear();
    sor1_select_start();
    sor1_z80_load();
    sor1_pads_ignore();
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF46u), 2u);
    sor1_w16(0xFFFF00u, (uint16_t)(sor1_r16(0xFFFF00u) + 2u));
    sor1_select_mode();
}
