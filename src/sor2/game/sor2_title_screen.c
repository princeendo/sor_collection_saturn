/*
 * The title screen (M2.2b): its main-loop mode handler, set-up, blinking
 * "press start" line and colour cycle, until start is pressed or the
 * demo begins.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    MODE = 0xFFFFFC00u,         /* word: the next main-loop mode */
    MODE_NOW = 0xFFFFFC02u,     /* byte: bit 7 set once the mode's set-up ran */
    TIMER = 0xFFFFFC04u,        /* word: frames to the demo */
    CYCLE_POS = 0xFFFFFC06u,    /* word: the colour cycle's record offset */
    PAD1_HELD = 0xFFFFFC08u,
    PAD1_PRESSED = 0xFFFFFC09u,
    PAD2_HELD = 0xFFFFFC0Au,
    PAD2_PRESSED = 0xFFFFFC0Bu,
    PRESS_START_A = 0xA0u,      /* start or A pressed */
    CHEAT_PAD1 = 0x18u,         /* held on pad 1 ... */
    CHEAT_PAD2 = 0x64u,         /* ... and pad 2 as start is pressed */
    CHEAT_FLAG = 0xFFFFFD11u,
    CYCLE_WAIT = 0xFFFFFC16u,   /* byte: frames to the cycle's next step */
    FC17 = 0xFFFFFC17u,
    PALETTE_DIRTY = 0xFFFFFC4Bu,
    DMA_PENDING = 0xFFFFFC54u,  /* byte; bit 0: a DMA for the VBlank handler */
    DMA_COMMAND = 0xFFFFFC56u,  /* long: the VRAM write command */
    DMA_LENGTH = 0xFFFFFC5Au,   /* long: VDP registers 20 and 19 */
    MODE2_COPY = 0xFFFFFDF6u,   /* word: the mode register 2 write ($81xx) */
    MODE2_DISPLAY = 0x40u,
    DMA_BUFFER = 0xFFFFA900u,   /* the unpacked graphics */
    OBJECTS = 0xFFFFEF00u,      /* $D00 bytes of objects cleared */
    OBJECT_LONGS = 0x340u,
    CYCLE_RECORDS = 0x005B90u,  /* four-byte records: wait, then three picks */
    CYCLE_COLOURS = 0x005BB0u,  /* overseas: colour pairs by pick */
    CYCLE_COLOURS_JP = 0x005BC0u,
    CYCLE_DST = 0xFFFFEC20u,    /* palette line 1 */
    PRESS_START = 0x005CE2u,    /* the blinking line, shown */
    PRESS_START_OFF = 0x005CF6u, /* and blanked */
    PRESS_START_CMD = 0x4A160003u,
    TITLE_TEXT1 = 0x005D0Au,
    TITLE_TEXT2 = 0x005D1Au,
    TITLE_PALETTE = 0x005D74u,  /* overseas */
    TITLE_PALETTE_JP = 0x005D34u,
    IO_VERSION = 0xA10001u,     /* bit 7: overseas */
    VDP_DATA = 0xC00000u,
    MODE_DEMO = 0x0008u,
    MODE_START = 0x000Cu,
    SOUND_TITLE = 0x0001u,
};

/*
 * @routine $005B1C
 *
 * One frame of the title's colour cycle: mark the palette to be sent
 * ($FFFC4B = $FF) and count $FFFC16 down; at 0, step $FFFC06 by 4 (to 0
 * after $1C) and take the record at $005B90 + $FFFC06: the next wait,
 * then three picks (each & $C) of colour pairs from $005BB0 ($005BC0 on
 * a Japanese console, bit 7 of $A10001 clear) for $FFEC2C/$FFEC34,
 * $FFEC2E/$FFEC36 and $FFEC30/$FFEC38. Its caller ($005A88) reads no
 * register it leaves.
 */
void sor2_title_cycle(void) {
    sor2_w8(PALETTE_DIRTY, 0xFFu);
    const uint8_t wait = (uint8_t)(sor2_r8(CYCLE_WAIT) - 1u);
    sor2_w8(CYCLE_WAIT, wait);
    if (wait != 0u) return;
    uint16_t pos = (uint16_t)(sor2_r16(CYCLE_POS) + 4u);
    if (pos == 0x0020u) pos = 0u;
    sor2_w16(CYCLE_POS, pos);
    const uint8_t *rec = sor2_data(CYCLE_RECORDS + (uint32_t)(int32_t)(int16_t)pos, 4u);
    sor2_w8(CYCLE_WAIT, rec[0]);
    const uint32_t pick[3] = { rec[1] & 0x0Cu, rec[2] & 0x0Cu, rec[3] & 0x0Cu };
    const uint32_t colours = (sor2_dev_read(IO_VERSION, 1u) & 0x80u) != 0u ? CYCLE_COLOURS : CYCLE_COLOURS_JP;
    for (uint32_t i = 0; i < 3u; i++) {
        sor2_w16(CYCLE_DST + 0x0Cu + 2u * i, sor2_be16(sor2_data(colours + pick[i], 2u)));
    }
    for (uint32_t i = 0; i < 3u; i++) {
        sor2_w16(CYCLE_DST + 0x14u + 2u * i, sor2_be16(sor2_data(colours + pick[i] + 2u, 2u)));
    }
}

/* The title's palette, by console region (bit 7 of $A10001). */
static uint32_t title_palette(void) {
    return (sor2_dev_read(IO_VERSION, 1u) & 0x80u) != 0u ? TITLE_PALETTE : TITLE_PALETTE_JP;
}

/* The title's set-up, after its first frame wait. */
static void title_setup(void) {
    sor2_w8(FC17, 0u);
    sor2_clear_screen();
    sor2_load_font();
    if ((sor2_dev_read(IO_VERSION, 1u) & 0x80u) != 0u) {
        (void)sor2_decompress(0x039018u, DMA_BUFFER);
        sor2_w32(DMA_COMMAND, 0x40000000u);
        sor2_w32(DMA_LENGTH, 0x941693C0u);
        sor2_w8(DMA_PENDING, (uint8_t)(sor2_r8(DMA_PENDING) | 0x01u));
        (void)sor2_draw_tile_map(0x038B94u, 0x61060003u, 0x21u, 0x10u);
    } else {
        (void)sor2_decompress(0x036EB4u, DMA_BUFFER);
        sor2_w32(DMA_COMMAND, 0x40000000u);
        sor2_w32(DMA_LENGTH, 0x941A9380u);
        sor2_w8(DMA_PENDING, (uint8_t)(sor2_r8(DMA_PENDING) | 0x01u));
        (void)sor2_draw_tile_map(0x0369A8u, 0x61040003u, 0x25u, 0x10u);
    }
    sor2_draw_text_at(TITLE_TEXT1);
    sor2_draw_text_at(TITLE_TEXT2);
    sor2_w16(TIMER, 0x0278u);
    sor2_w16(CYCLE_POS, 0u);
    sor2_w8(CYCLE_WAIT, 0x3Cu);
    for (uint32_t i = 0; i < OBJECT_LONGS; i++) sor2_w32(OBJECTS + 4u * i, 0u);
    sor2_fade_in(title_palette(), 0u, 0x1Fu, 2u);
    sor2_sound_request(SOUND_TITLE);
}

/* A later frame's work, after its frame wait: start (or A) leaves for
 * mode $0C (with the cheat flag when pads 1 and 2 hold $18 and $64), the
 * timer's end for the demo (mode 8), each with a fade out; otherwise the
 * blinking line and the colour cycle. */
static void title_frame_end(void) {
    if (((sor2_r8(PAD1_PRESSED) | sor2_r8(PAD2_PRESSED)) & PRESS_START_A) != 0u) {
        if (sor2_r8(PAD1_HELD) == CHEAT_PAD1 && sor2_r8(PAD2_HELD) == CHEAT_PAD2) sor2_w8(CHEAT_FLAG, 0xFFu);
        sor2_w16(MODE, MODE_START);
        sor2_fade_out(title_palette(), 0u, 0x1Fu, 2u);
        return;
    }
    const uint32_t line = (sor2_r16(TIMER) & 0x30u) != 0u ? PRESS_START : PRESS_START_OFF;
    sor2_vdp_ctrl32(PRESS_START_CMD);
    sor2_draw_text(line, VDP_DATA);
    sor2_title_cycle();
    const uint16_t timer = (uint16_t)(sor2_r16(TIMER) - 1u);
    sor2_w16(TIMER, timer);
    if (timer != 0u) return;
    sor2_w16(MODE, MODE_DEMO);
    sor2_fade_out(title_palette(), 0u, 0x1Fu, 2u);
}

/*
 * @routine $005A42
 *
 * The title screen's main-loop mode handler (the main loop at $000490
 * calls it once a frame). The first call (bit 7 of $FFFC02 clear; it is
 * set) turns the display off, waits a frame and sets the screen up: the
 * screen cleared, the font, the title's graphics unpacked for a DMA in
 * VBlank and its map (by console region), two lines of text, the timer
 * $FFFC04 = $278, the cycle's state, the objects at $FFEF00 cleared, a
 * fade in and sound request 1. Each later call waits a frame and then
 * runs the frame's work. The interrupt masking (ORI #$0700,SR) is left
 * out. Its caller reads no register it leaves.
 */
void sor2_title_screen(void) {
    const uint8_t now = sor2_r8(MODE_NOW);
    sor2_w8(MODE_NOW, (uint8_t)(now | 0x80u));
    if ((now & 0x80u) == 0u) {
        sor2_w8(MODE2_COPY + 1u, (uint8_t)(sor2_r8(MODE2_COPY + 1u) & ~MODE2_DISPLAY));
        sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
        sor2_wait_frames(0u);
        title_setup();
        return;
    }
    sor2_wait_frames(0u);
    title_frame_end();
}
