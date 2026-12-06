/*
 * Clearing VRAM with VDP fills and loading the HUD font by DMA at a screen
 * change (M2.2b). Port writes go out in the original's order and sizes
 * (sor2_dev_write); the VDP status and Z80 bus polls are device reads
 * (sor2_dev_read). The original masks interrupts around a fill (ORI
 * #$0700,SR) and restores SR after; that is left out.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    VDP_DATA = 0xC00000u,
    VDP_CTRL = 0xC00004u,
    VDP_DMA_BUSY = 0x0002u,         /* status bit 1: a DMA in progress */
    MODE2_COPY = 0xFFFFFDF6u,       /* word: the mode register 2 write ($81xx) */
    MODE2_DMA = 0x0010u,            /* its DMA enable bit */
    CRAM_START = 0xC0000000u,       /* CRAM write at 0 */
    VRAM_START = 0x40000000u,       /* VRAM write at 0 */
    VRAM_PLANE_A = 0x40000003u,     /* VRAM write at $C000 (register 2: $30) */
    VRAM_PLANE_B = 0x60000003u,     /* VRAM write at $E000 (register 4: $07) */
    VRAM_WINDOW = 0x50000003u,      /* VRAM write at $D000 (register 3: $34) */
    PALETTE_BUFFER = 0xFFFFEC00u,   /* 32 longs: the colours sent each frame */
    PALETTE_DIRTY = 0xFFFFFC4Bu,    /* byte: $FF, send the buffer */
    FONT_BASE = 0xFFFFFC12u,        /* word: the HUD's tile base */
    FONT_TILE_BASE = 0x8760u,
    Z80_BUS = 0xA11100u,            /* write $0100: request the bus; read bit 0: not yet granted */
    FONT_FIRST_WORD = 0x032000u,    /* the font's first word (the DMA's source) */
};

/*
 * @routine $0016F6
 *
 * Fill `len` + 1 bytes of VRAM (D7.W, the DMA length) from the VRAM write
 * command `cmd` (D5) with zero (D6, which it clears itself) by a VDP DMA
 * fill: auto-increment 1, mode 2 with DMA enabled (from $FFFDF6), the
 * length into registers 19 and 20, register 23 = $80 (fill), the command
 * with its DMA bit, the fill byte to the data port, then wait while the
 * status port's DMA bit is set, and set mode 2 and the auto-increment (2)
 * back. Its callers ($001670, $0245AC and the fills below) read none of
 * the registers it leaves (D4, D5, D6, A4).
 */
void sor2_vram_fill(uint32_t cmd, uint16_t len) {
    sor2_vdp_ctrl(0x8F01u);
    sor2_vdp_ctrl((uint16_t)(sor2_r16(MODE2_COPY) | MODE2_DMA));
    sor2_vdp_ctrl32(0x94009300u | (uint32_t)(len >> 8) << 16 | (uint32_t)(len & 0xFFu));
    sor2_vdp_ctrl(0x9780u);
    sor2_vdp_ctrl32(cmd | 0x40000080u);
    sor2_dev_write(VDP_DATA, 0u, 1u);
    while ((sor2_dev_read(VDP_CTRL, 2u) & VDP_DMA_BUSY) != 0u) {
    }
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
    sor2_vdp_ctrl(0x8F02u);
}

/*
 * @routine $0016D4
 *
 * Clear the window plane's $E00 bytes at VRAM $D000 (a fill of $DFF + 1).
 * Its caller ($001680) reads no register it leaves.
 */
void sor2_clear_window(void) { sor2_vram_fill(VRAM_WINDOW, 0x0DFFu); }

/*
 * @routine $0016E0
 *
 * Clear plane A's $1000 bytes at VRAM $C000. Its callers ($001678,
 * $008AB8, $022038 and others) read no register it leaves.
 */
void sor2_clear_plane_a(void) { sor2_vram_fill(VRAM_PLANE_A, 0x0FFFu); }

/*
 * @routine $0016EC
 *
 * Clear plane B's $1000 bytes at VRAM $E000. Its callers ($00167C,
 * $008ABC, $022032 and others) read no register it leaves.
 */
void sor2_clear_plane_b(void) { sor2_vram_fill(VRAM_PLANE_B, 0x0FFFu); }

/* The code at $0017F0, the shared ending of $00164C and $001666 (reached
 * only by their BRA, not an entry): mark the palette buffer to be sent
 * and clear its 32 longs. */
static void clear_palette_buffer(void) {
    sor2_w8(PALETTE_DIRTY, 0xFFu);
    for (uint32_t i = 0; i < 32u; i++) sor2_w32(PALETTE_BUFFER + 4u * i, 0u);
}

/*
 * @routine $001666
 *
 * Clear the screen's VRAM: the first $20 bytes of tiles (VRAM 0, a fill
 * of $1F + 1), the first sprite, plane A, plane B and the window, then the
 * palette buffer (marked to be sent). Its callers ($0058C2, $00FC46) and
 * $00164C's read no register it leaves.
 */
void sor2_clear_vram(void) {
    sor2_vram_fill(VRAM_START, 0x001Fu);
    sor2_clear_sprites();
    sor2_clear_plane_a();
    sor2_clear_plane_b();
    sor2_clear_window();
    clear_palette_buffer();
}

/*
 * @routine $00164C
 *
 * Clear the screen: the first colour in CRAM, the first H scroll long and
 * VSRAM, then as $001666. Its callers ($00031A, $00579A and the other
 * screen set-ups) read no register it leaves.
 */
void sor2_clear_screen(void) {
    sor2_vdp_ctrl32(CRAM_START);
    sor2_vdp_data(0u);
    sor2_clear_hscroll();
    sor2_clear_vscroll();
    sor2_clear_vram();
}

/*
 * @routine $001C40
 *
 * Set the HUD's tile base $FFFC12 to $8760 and load the font: with the
 * Z80's bus taken ($A11100 = $0100, then wait while bit 0 reads set), a
 * VDP DMA of $5F0 words from the cartridge at $032000 to VRAM $F000 (mode
 * 2 with DMA enabled, registers 19-23, the command written as two words,
 * $7000 and $0083), mode 2 back, the font's first word written again by
 * the CPU at $F000, and the bus given back. Its callers ($0057A0,
 * $005BF6 and the other screen set-ups) read no register it leaves.
 */
void sor2_load_font(void) {
    sor2_w16(FONT_BASE, FONT_TILE_BASE);
    sor2_dev_write(Z80_BUS, 0x0100u, 2u);
    while ((sor2_dev_read(Z80_BUS, 1u) & 0x01u) != 0u) {
    }
    sor2_vdp_ctrl((uint16_t)(sor2_r16(MODE2_COPY) | MODE2_DMA));
    sor2_vdp_ctrl32(0x940593F0u);
    sor2_vdp_ctrl32(0x96909500u);
    sor2_vdp_ctrl(0x9701u);
    sor2_vdp_ctrl(0x7000u);
    sor2_vdp_ctrl(0x0083u);
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
    sor2_vdp_ctrl32(0x70000003u);
    sor2_vdp_data(sor2_be16(sor2_data(FONT_FIRST_WORD, 2u)));
    sor2_dev_write(Z80_BUS, 0x0000u, 2u);
}
