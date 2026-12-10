/*
 * The reset code and the main loop (M2.2b): the cartridge's entry from
 * the reset vector, the hardware set-up, then one mode handler a frame
 * from the table at $00118C. Device accesses go through sor2_dev_read and
 * sor2_dev_write in the original's order and sizes. Left out: the stack
 * and USP set-up, the status register writes (MOVE #$2700,SR at $000290,
 * ANDI #$F8FF,SR at $000466) and the register reload from work RAM
 * (MOVEM.L (A6),D0-A6 at $00028C), which no handler reads.
 */
#include "sor2_game.h"

bool g_sor2_jpeu, g_sor2_lock_bypass;

enum {
    SCREEN_MODE = 0xFFFFFC00u,  /* word: the next mode, $FFFF for none */
    MODE_FLAGS = 0xFFFFFC02u,   /* word: the mode ($7C bits index the table) */
    MODE_TABLE = 0x00118Cu,     /* 32 handler addresses */
    VDP_DATA = 0xC00000u,
    VDP_CTRL = 0xC00004u,
    PSG = 0xC00011u,
    IO_VERSION = 0xA10001u,
    IO_CTRL1 = 0xA10008u,       /* the port 1, 2 control registers */
    IO_CTRL3 = 0xA1000Cu,       /* the expansion port's control register */
    IO_SERIAL = 0xA1000Du,
    Z80_BUSREQ = 0xA11100u,
    Z80_RESET = 0xA11200u,
    TMSS = 0xA14000u,
    VDP_REGS = 0x0002B0u,       /* 24 register values */
    OPTIONS = 0x000360u,        /* 160 bytes: the default high score table */
};

/* $00046A: the main loop, entered from the reset code ($000466) and never
 * left. Each pass takes a pending mode ($FFFC00 != $FFFF moves to
 * $FFFC02, and $FFFC00 = $FFFF) and calls the table's handler for
 * $FFFC02 & $7C ($000490). Each handler waits for at least one frame.
 *
 * The stage frame and the duel ($01010E) get D3.B as 0: on the 68000 it
 * is what the last pass left (the previous frame's objects), which no
 * lifted routine returns; see tests/parity/sor2/00762C.c for where D3.B
 * reaches work RAM.
 * The table's slots 11-21 hold the VBlank handlers ($00118C is followed by
 * $0011B8's table and shares the last of it); slots 22-31 hold code words,
 * which the original would jump into. A target no Stage 1 route runs is
 * outside the slice. */
static void mode_handler(uint32_t target) {
    switch (target) {
    case 0x00574Cu: sor2_logo_screen(); break;
    case 0x005A42u: sor2_title_screen(); break;
    case 0x00670Au: sor2_mode_menu(); break;
    case 0x006264u: sor2_best_players_screen(); break;
    case 0x00762Cu: sor2_stage_frame(0u); break;
    case 0x0069BEu: sor2_select_screen(); break;
    case 0x022F34u: sor2_intro_frame(); break;
    case 0x0011E4u: sor2_vblank_idle(); break;
    case 0x00093Eu: sor2_vblank_game(); break;
    case 0x023564u: sor2_story_vblank(); break;
    case 0x021FD4u: sor2_ending_frame(); break;
    case 0x00F830u: sor2_options_screen(); break;
    case 0x01010Eu: sor2_duel_frame(0u); break;
    case 0x005DB4u: sor2_demo_frame(0u); break;
    default: sor2_outside_slice(target); break; /* slots 22-31 */
    }
}

/*
 * @routine $00046A
 */
void sor2_main_loop(void) {
    for (;;) {
        const uint16_t next = sor2_r16(SCREEN_MODE);
        if (next != 0xFFFFu) {
            sor2_w16(SCREEN_MODE, 0xFFFFu);
            sor2_w16(MODE_FLAGS, next);
        }
        mode_handler(sor2_be32(sor2_data(MODE_TABLE + (sor2_r16(MODE_FLAGS) & 0x7Cu), 4u)));
    }
}

/* $000218-$000294: a cold start: TMSS, the VDP's registers and VRAM fill,
 * the Z80 stopped and reset, work RAM, CRAM and VSRAM cleared, the PSG
 * silenced. */
static void cold_start(void) {
    if ((sor2_dev_read(IO_VERSION, 1u) & 0x0Fu) != 0u) sor2_dev_write(TMSS, 0x53454741u, 4u); /* 'SEGA' */
    (void)sor2_dev_read(VDP_CTRL, 2u);
    const uint8_t *regs = sor2_data(VDP_REGS, 24u);
    for (unsigned i = 0; i < 24u; i++) sor2_dev_write(VDP_CTRL, 0x8000u + (i << 8) + regs[i], 2u);
    sor2_dev_write(VDP_CTRL, 0x40000080u, 4u); /* a VRAM fill */
    sor2_dev_write(VDP_DATA, 0u, 2u);
    sor2_dev_write(Z80_BUSREQ, 0x0100u, 2u);
    sor2_dev_write(Z80_RESET, 0x0100u, 2u);
    while ((sor2_dev_read(Z80_BUSREQ, 1u) & 0x01u) != 0u) {
    }
    /* $000256-$00025C: 38 bytes from $0002CC to the Z80's RAM ($A00000), a
     * stub the sound driver replaces; part of the sound driver boundary
     * (sor2_sound_driver(0x04000C) below). */
    sor2_dev_write(Z80_RESET, 0u, 2u);
    sor2_dev_write(Z80_BUSREQ, 0u, 2u);
    sor2_dev_write(Z80_RESET, 0x0100u, 2u);
    for (uint32_t a = 0xFFFFFFFCu; a >= 0xFFFF0000u; a -= 4u) sor2_w32(a, 0u);
    sor2_dev_write(VDP_CTRL, 0x81048F02u, 4u);
    sor2_dev_write(VDP_CTRL, 0xC0000000u, 4u); /* CRAM */
    for (unsigned i = 0; i < 32u; i++) sor2_dev_write(VDP_DATA, 0u, 4u);
    sor2_dev_write(VDP_CTRL, 0x40000010u, 4u); /* VSRAM */
    for (unsigned i = 0; i < 20u; i++) sor2_dev_write(VDP_DATA, 0u, 4u);
    static const uint8_t silence[4] = {0x9Fu, 0xBFu, 0xDFu, 0xFFu};
    for (unsigned i = 0; i < 4u; i++) sor2_dev_write(PSG, silence[i], 1u);
    sor2_dev_write(Z80_RESET, 0u, 2u);
}

/*
 * @routine $000208
 *
 * The reset: a cold start unless a port's control register is set ($A10008
 * long, then $A1000C word; a soft reset), the VDP's DMA waited out, its
 * registers ($0015F4) and the screen ($00164C). The cartridge checksum
 * ($000320-$000348: the words from $000200 to the end at $0001A4,
 * compared with $00018E; on a mismatch $00034C-$00035E loops forever on a
 * red screen) takes its passing path here: the build checks the
 * cartridge's SHA-256 before it extracts anything from it, so the sum
 * always matches. When bit 6 of $A1000D (the expansion port's control
 * register) is clear, as at power on: the option words ($FFFD04 = 4,
 * $FFFD06 = 2, the rest 0) and 160 bytes from $000360 at $FFFD30 (the
 * high score table). Then $FFE7B0-$FFFCFF cleared, the
 * ports ($001998), the sound driver's start ($04000C) and the main loop.
 */
void sor2_reset(void) {
    bool warm = sor2_dev_read(IO_CTRL1, 4u) != 0u;
    if (!warm) warm = sor2_dev_read(IO_CTRL3, 2u) != 0u;
    if (!warm) cold_start();
    (void)sor2_dev_read(VDP_CTRL, 2u); /* $000302 */
    while ((sor2_dev_read(VDP_CTRL, 2u) & 0x0002u) != 0u) {
    }
    sor2_vdp_init_regs();
    sor2_clear_screen();
    if ((sor2_dev_read(IO_SERIAL, 1u) & 0x40u) == 0u) {
        sor2_w16(0xFFFFFD04u, 4u);
        sor2_w16(0xFFFFFD06u, 2u);
        sor2_w16(0xFFFFFD08u, 0u);
        sor2_w16(0xFFFFFD0Au, 0u);
        sor2_w16(0xFFFFFD0Cu, 0u);
        sor2_w16(0xFFFFFD0Eu, 0u);
        sor2_w16(0xFFFFFD28u, 0u);
        sor2_w16(0xFFFFFD12u, 0u);
        sor2_w8(0xFFFFFD14u, 0u);
        sor2_w8(0xFFFFFD11u, 0u);
        const uint8_t *options = sor2_data(OPTIONS, 160u);
        for (uint32_t i = 0; i < 160u; i++) sor2_w8(0xFFFFFD30u + i, options[i]);
    }
    for (uint32_t a = 0xFFFFE7B0u; a < 0xFFFFFD00u; a += 4u) sor2_w32(a, 0u);
    sor2_init_io_ports();
    sor2_sound_driver(0x04000Cu);
    sor2_main_loop();
}
