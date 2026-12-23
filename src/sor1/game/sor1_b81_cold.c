/* Batch 81, the entry no route runs while a stage loads or plays: the reset. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004, PSG = 0xC00011, Z80_BUS = 0xA11100,
       Z80_RESET = 0xA11200, VERSION = 0xA10001, TMSS = 0xA14000 };

/* The mode $FFFF00, by the table at $0003BA. */
static void mode_step(uint16_t mode) {
    switch (mode) {
    case 0x00u: sor1_first_screen_start(); break;
    case 0x02u: sor1_first_screen_mode(); break;
    case 0x04u: sor1_opening_mode_start(); break;
    case 0x06u: sor1_opening_mode(); break;
    case 0x08u: sor1_opening_mode_end(); break;
    case 0x0Au: sor1_title_mode(); break;
    case 0x0Cu: sor1_scores_open(); break;
    case 0x0Eu: sor1_restart_check(); break;
    case 0x10u: sor1_menu_mode_start(); break;
    case 0x12u: sor1_menu_mode(); break;
    case 0x14u: sor1_play_start(); break;
    case 0x16u: sor1_play_frame(); break;
    case 0x18u: sor1_bonus_mode_start(); break;
    case 0x1Au: sor1_bonus_mode(); break;
    case 0x1Cu: sor1_credits_mode_start(); break;
    case 0x1Eu: sor1_credits_mode(); break;
    case 0x20u: sor1_select_mode_start(); break;
    case 0x22u: sor1_select_mode(); break;
    case 0x24u: sor1_ending_mode_start(); break;
    case 0x26u: sor1_ending_mode(); break;
    case 0x28u: sor1_play_open(); break;
    case 0x2Au: sor1_opening(); break;
    default: sor1_outside_slice(0x0003AAu); break; /* past the table */
    }
}

/* $00021A-$0002A2: a cold start: TMSS, the VDP's registers and its memories, the Z80 stopped
 * and reset, work RAM and the PSG, from the table at $0002A4. The 40 bytes the original puts in
 * the Z80's RAM here ($000258) are left out: they are the sound chip's idle program, which the
 * Saturn does not have, and sor1_z80_load() then loads over them. No check sees that. */
static void cold_start(void) {
    if ((sor1_dev_read(VERSION, 1u) & 0x0Fu) != 0u) sor1_dev_write(TMSS, 0x53454741u, 4u); /* 'SEGA' */
    (void)sor1_dev_read(VDP_CTRL, 2u);
    const uint8_t *regs = sor1_data(0x0002C4u, 24u);
    for (uint32_t i = 0u; i < 24u; i++) sor1_dev_write(VDP_CTRL, 0x8000u + (i << 8) + regs[i], 2u);
    sor1_dev_write(VDP_CTRL, 0x40000080u, 4u); /* a VRAM fill */
    sor1_dev_write(VDP_DATA, 0u, 2u);
    sor1_dev_write(Z80_BUS, 0x0100u, 2u);
    sor1_dev_write(Z80_RESET, 0x0100u, 2u);
    while ((sor1_dev_read(Z80_BUS, 1u) & 1u) != 0u) {}
    sor1_dev_write(Z80_RESET, 0u, 2u);
    sor1_dev_write(Z80_BUS, 0u, 2u);
    sor1_dev_write(Z80_RESET, 0x0100u, 2u);
    for (uint32_t to = 0xFF0000u; to < 0x1000000u; to += 128u) (void)sor1_fill128(to, 0u);
    sor1_dev_write(VDP_CTRL, 0x81048F02u, 4u);
    sor1_dev_write(VDP_CTRL, 0xC0000000u, 4u);
    for (uint32_t i = 0u; i < 32u; i++) sor1_dev_write(VDP_DATA, 0u, 4u);
    sor1_dev_write(VDP_CTRL, 0x40000010u, 4u);
    for (uint32_t i = 0u; i < 20u; i++) sor1_dev_write(VDP_DATA, 0u, 4u);
    const uint8_t *quiet = sor1_data(0x000304u, 4u);
    for (uint32_t i = 0u; i < 4u; i++) sor1_dev_write(PSG, quiet[i], 1u);
    sor1_dev_write(Z80_RESET, 0u, 2u);
}

/* $000200 (two NOPs) and $000208, not accepted entries yet: mode $02 has no routine here.
 * The reset, then the main loop: a mode's step and a frame's wait, for ever. The original
 * also sums the cartridge ($00032A-$00034A) and stops on a red screen ($000412) if the sum is
 * wrong; the build checks the cartridge's SHA-256 before it takes anything from it, so only the
 * passing path is here. Bit 6 of $A1000D is clear at power on: then $FFFF40-$FFFFFF too. */
void sor1_reset(void) {
    if (sor1_dev_read(0xA10008u, 4u) == 0u && sor1_dev_read(0xA1000Cu, 2u) == 0u) cold_start();
    const uint8_t version = (uint8_t)sor1_dev_read(VERSION, 1u);
    if ((version & 0x0Fu) != 0u) sor1_dev_write(TMSS, 0x53454741u, 4u);
    if ((sor1_dev_read(0xA1000Du, 1u) & 0x40u) == 0u) {
        (void)sor1_fill128(0xFFFF40u, 0u);
        sor1_fill64(0xFFFFC0u, 0u);
        sor1_w8(0xFFFF44u, version);
        sor1_table_ff4a();
        sor1_options_reset();
    }
    for (uint32_t to = 0xFF0000u; to < 0xFFFD00u; to += 128u) (void)sor1_fill128(to, 0u);
    sor1_fill64(0xFFFF00u, 0u);
    sor1_ports_start();
    sor1_vdp_clear();
    sor1_z80_load();
    sor1_options_default();
    for (;;) {
        mode_step(sor1_r16(0xFFFF00u));
        sor1_frame_wait();
    }
}
