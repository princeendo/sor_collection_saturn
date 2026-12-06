/*
 * The boot logo screen (M2.2b): its main-loop mode handler, set-up and
 * colour cycle, then the region check that leads to the title or stops
 * on the lockout message.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    MODE = 0xFFFFFC00u,        /* word: the next main-loop mode ($FFFF: none) */
    MODE_NOW = 0xFFFFFC02u,    /* byte: bit 7 set once the mode's set-up ran */
    TIMER = 0xFFFFFC04u,       /* word: frames left on the screen */
    CYCLE_POS = 0xFFFFFC06u,   /* word: the colour cycle's offset (negative: done) */
    PAD1_PRESSED = 0xFFFFFC09u,
    PAD2_PRESSED = 0xFFFFFC0Bu,
    PRESS_START_A = 0xA0u,     /* start or A pressed */
    CYCLE_WAIT = 0xFFFFFC16u,  /* byte: frames to the cycle's next step */
    FC17 = 0xFFFFFC17u,        /* byte: cleared at a screen change */
    FC40 = 0xFFFFFC40u,
    FC41 = 0xFFFFFC41u,
    PALETTE_DIRTY = 0xFFFFFC4Bu, /* byte: $FF, send the palette buffer */
    FC5E = 0xFFFFFC5Eu,
    MODE2_COPY = 0xFFFFFDF6u,  /* word: the mode register 2 write ($81xx) */
    MODE2_DISPLAY = 0x40u,     /* its low byte's display enable bit */
    MODE2_DMA = 0x10u,         /* its low byte's DMA enable bit */
    PALETTE_BUFFER = 0xFFFFEC00u,
    CYCLE_COLOURS = 0x00584Cu, /* the cycle's colours, from CYCLE_POS on */
    CYCLE_DST = 0xFFFFEC04u,   /* 11 colours of palette line 0 */
    LOGO_PALETTE = 0x005846u,  /* the palette record ($001808) */
    LOGO_REGISTERS = 0x005996u, /* nine VDP register words */
    LOGO_TILES = 0x03A4A8u,    /* the logo's tiles, sent by DMA */
    LOGO_MAP = 0x03AAC8u,      /* its tile map, 12 x 4 words */
    LOCKOUT_TEXT1 = 0x0059A8u, /* the four lines of the region message */
    LOCKOUT_TEXT2 = 0x0059D2u,
    LOCKOUT_TEXT3 = 0x0059F6u,
    LOCKOUT_TEXT4 = 0x005A20u,
    LOCKOUT_PALETTE = 0x00A5E0u,
    IO_VERSION = 0xA10001u,    /* bit 7: overseas; bit 6: PAL */
    Z80_BUS = 0xA11100u,
    MODE_AFTER_LOGO = 0x0024u,
};

/*
 * @routine $00581A
 *
 * One frame of the logo's colour cycle: mark the palette to be sent
 * ($FFFC4B = $FF) and count $FFFC16 down; when it passes 0, set it to 1
 * and, while $FFFC06 is not negative, take 2 from it and copy 11
 * colours from $00584C + the old $FFFC06 to $FFEC04. Its caller
 * ($005756) reads no register it leaves.
 */
void sor2_logo_cycle(void) {
    sor2_w8(PALETTE_DIRTY, 0xFFu);
    const uint8_t wait = (uint8_t)(sor2_r8(CYCLE_WAIT) - 1u);
    sor2_w8(CYCLE_WAIT, wait);
    if ((wait & 0x80u) == 0u) return;
    sor2_w8(CYCLE_WAIT, 1u);
    const uint16_t pos = sor2_r16(CYCLE_POS);
    if ((pos & 0x8000u) != 0u) return;
    sor2_w16(CYCLE_POS, (uint16_t)(pos - 2u));
    const uint32_t src = CYCLE_COLOURS + (uint32_t)(int32_t)(int16_t)pos;
    const uint8_t *colours = sor2_data(src, 22u);
    for (uint32_t i = 0; i < 11u; i++) sor2_w16(CYCLE_DST + 2u * i, sor2_be16(colours + 2u * i));
}

/* The display off: bit 6 of $FFFDF7 cleared and $FFFDF6 written to the VDP. */
static void display_off(void) {
    sor2_w8(MODE2_COPY + 1u, (uint8_t)(sor2_r8(MODE2_COPY + 1u) & ~MODE2_DISPLAY));
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
}

/* The logo screen's set-up, after its first frame wait. */
static void logo_setup(void) {
    display_off();
    sor2_w8(FC17, 0u);
    sor2_clear_screen();
    const uint8_t *regs = sor2_data(LOGO_REGISTERS, 18u);
    for (uint32_t i = 0; i < 9u; i++) sor2_vdp_ctrl(sor2_be16(regs + 2u * i));
    sor2_clear_vram();
    sor2_w16(PALETTE_BUFFER, 0u);
    sor2_load_palette(LOGO_PALETTE);
    /* The logo's tiles: a DMA of $0310 words from $03A4A8 to VRAM $0020,
     * with the Z80 off the bus, then the first word again by the CPU. */
    sor2_dev_write(Z80_BUS, 0x0100u, 2u);
    while ((sor2_dev_read(Z80_BUS, 1u) & 0x01u) != 0u) {
    }
    sor2_vdp_ctrl((uint16_t)(sor2_r16(MODE2_COPY) | MODE2_DMA));
    sor2_vdp_ctrl32(0x94039310u);
    sor2_vdp_ctrl32(0x96D29554u);
    sor2_vdp_ctrl(0x9701u);
    sor2_vdp_ctrl(0x4020u);
    sor2_vdp_ctrl(0x0080u);
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
    sor2_vdp_ctrl32(0x40200000u);
    sor2_vdp_data(sor2_be16(sor2_data(LOGO_TILES, 2u)));
    sor2_dev_write(Z80_BUS, 0x0000u, 2u);
    (void)sor2_draw_tile_map(LOGO_MAP, 0x461C0003u, 0x0Bu, 0x03u);
    sor2_vdp_ctrl32(0x46300003u);
    sor2_dev_write(0xC00000u, 0x00300031u, 4u);
    sor2_w16(CYCLE_POS, 0x0028u);
    sor2_w16(TIMER, 0x012Cu);
    sor2_w8(CYCLE_WAIT, 0x0Au);
    sor2_sound_request(0x0000u);
    sor2_wait_frames(0u);
    sor2_w8(MODE2_COPY + 1u, (uint8_t)(sor2_r8(MODE2_COPY + 1u) | MODE2_DISPLAY));
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
}

/* The logo's end, after the display is off and a frame has passed: the
 * region check. An overseas NTSC console goes on to mode $24; any other
 * shows the lockout message and stays there. */
static void logo_end(void) {
    sor2_w8(FC17, 0u);
    sor2_clear_screen();
    sor2_load_font();
    if ((sor2_dev_read(IO_VERSION, 1u) & 0x40u) == 0u && (sor2_dev_read(IO_VERSION, 1u) & 0x80u) != 0u) {
        sor2_w16(FC5E, 0u);
        sor2_w8(FC40, 0u);
        sor2_w8(FC41, 0u);
        sor2_w16(MODE, MODE_AFTER_LOGO);
        return;
    }
    sor2_draw_text_at(LOCKOUT_TEXT1);
    sor2_draw_text_at(LOCKOUT_TEXT2);
    sor2_draw_text_at(LOCKOUT_TEXT3);
    sor2_draw_text_at(LOCKOUT_TEXT4);
    sor2_fade_in(LOCKOUT_PALETTE, 0u, 0x1Fu, 2u);
    for (;;) sor2_wait_frames(0u);
}

/* A later frame's end, after its frame wait: on start or A, or when the
 * timer runs out, the display off, a frame, and the region check. */
static void logo_frame_end(void) {
    if (((sor2_r8(PAD1_PRESSED) | sor2_r8(PAD2_PRESSED)) & PRESS_START_A) == 0u) {
        const uint16_t timer = (uint16_t)(sor2_r16(TIMER) - 1u);
        sor2_w16(TIMER, timer);
        if (timer != 0u) return;
    }
    display_off();
    sor2_wait_frames(0u);
    logo_end();
}

/*
 * @routine $00574C
 *
 * The boot logo's main-loop mode handler (the main loop at $000490 calls
 * it once a frame). The first call (bit 7 of $FFFC02 clear; it is set)
 * waits a frame and sets the screen up: display off, the screen and VRAM
 * cleared, nine VDP registers from $005996, the palette $005846, the
 * logo's tiles by DMA and its map, the cycle's state, sound request 0, a
 * frame, display on. Each later call runs the colour cycle ($00581A) and
 * waits a frame; then, when start or A is pressed on either pad or the
 * timer $FFFC04 runs out, it turns the display off, waits a frame and
 * checks the region. The interrupt masking (ORI #$0700,SR) is left out.
 * Its caller reads no register it leaves.
 */
void sor2_logo_screen(void) {
    const uint8_t now = sor2_r8(MODE_NOW);
    sor2_w8(MODE_NOW, (uint8_t)(now | 0x80u));
    if ((now & 0x80u) == 0u) {
        sor2_wait_frames(0u);
        logo_setup();
        return;
    }
    sor2_logo_cycle();
    sor2_wait_frames(0u);
    logo_frame_end();
}
