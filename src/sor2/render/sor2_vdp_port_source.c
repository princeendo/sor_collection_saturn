/*
 * The VDP port decoder's DMA source for SoR2's Saturn build
 * (sor2_vdp_port.h): work RAM ($E00000-$FFFFFF, the 64 KiB mirrored) from
 * g_wram, cartridge addresses from the packs through sor2_data(). The
 * decoder never asks across a 64 KiB boundary, so a work RAM run is one
 * piece of g_wram. Anything else is sor2_data's fault report. The host
 * check supplies its own (tools/host_ref/mdrt/run_mdrt.c, MDRT_PORT_CHECK).
 */
#include "sor2_vdp_port.h"

#include "../game/sor2_game.h"

const uint8_t *sor2_vdp_port_source(uint32_t m68k_addr, uint32_t len) {
    m68k_addr &= 0xFFFFFFu;
    if (m68k_addr >= 0xE00000u && (m68k_addr & 0xFFFFu) + len <= SOR_GAME_WRAM_SIZE) {
        return &g_wram[m68k_addr & 0xFFFFu];
    }
    return sor2_data(m68k_addr, len);
}
