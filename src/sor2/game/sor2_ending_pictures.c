/*
 * The ending's pictures and credits (mode $1C, M2.2c): the choice of each
 * picture's graphics and of each credits page's text list, a picture
 * drawn, the screen set up, and the end's font. The ending loop at
 * $021FD4 reaches these through its own tables and calls.
 */
#include "sor2_game.h"

SOR2_COLD_CODE

enum {
    PIC_TILES = 0xFFFF9142u,   /* long: the picture's LZ tiles */
    PIC_MAP = 0xFFFF9146u,     /* long: its LZ tile map */
    PIC_PALETTE = 0xFFFF914Au, /* long: its colours */
    PIC_TIME = 0xFFFF910Eu,    /* word: the frames it stays */
    PIC_FRAMES = 0x0168u,
    TEXT_LIST = 0xFFFF9164u,   /* longs: the page's text pointers, 0 ends */
    TEXT_HANDLER = 0xFFFF9154u, /* long: the text's per-frame code */
    TEXT_913E = 0xFFFF913Eu,   /* byte */
    TEXT_913F = 0xFFFF913Fu,   /* byte */
    TEXT_9150 = 0xFFFF9150u,   /* byte */
    TEXT_9152 = 0xFFFF9152u,   /* word */
    MAP_BUFFER = 0xFFFFA900u,
    MODE2_COPY = 0xFFFFFDF6u,  /* word: the mode register 2 write ($81xx) */
    MODE2_DISPLAY = 0x40u,     /* in its low byte: the display on */
    MODE2_DMA = 0x0010u,
    Z80_BUS = 0xA11100u,       /* write $0100: request the bus; read bit 0: not yet granted */
    FONT_STREAM = 0x02FF80u,   /* LZ: the end's font */
    FONT_BUFFER = 0xFFFF0000u,
    FONT_DMA_SRC = 0xFFFF4080u, /* the DMA's source in it */
    FONT_9032 = 0xFFFF9032u,   /* word */
};

static void set_picture(uint32_t tiles, uint32_t map, uint32_t palette) {
    sor2_w32(PIC_TILES, tiles);
    sor2_w32(PIC_MAP, map);
    sor2_w32(PIC_PALETTE, palette);
    sor2_w16(PIC_TIME, PIC_FRAMES);
}

/*
 * @routine $022072
 *
 * The ending's picture 0 (the BRA table at $022072, by $FF9140): its LZ
 * tiles $FF9142, LZ map $FF9146 and colours $FF914A, and $FF910E = $168
 * frames. Its caller ($02204E) reads no register it leaves; so for the
 * other four.
 */
void sor2_ending_picture0(void) { set_picture(0x028F56u, 0x02EEC6u, 0x02F884u); }

/* @routine $022076: picture 1. */
void sor2_ending_picture1(void) { set_picture(0x029FAAu, 0x02F07Cu, 0x02F8A6u); }

/* @routine $02207A: picture 2. */
void sor2_ending_picture2(void) { set_picture(0x02AA04u, 0x02F222u, 0x02F8C8u); }

/* @routine $02207E: picture 3. */
void sor2_ending_picture3(void) { set_picture(0x02BB5Au, 0x02F3B2u, 0x02F8EAu); }

/* @routine $022082: picture 4. */
void sor2_ending_picture4(void) { set_picture(0x02CB40u, 0x02F524u, 0x02F90Cu); }

/* The page's text pointers to $FF9164, then a 0 long. */
static void set_texts(const uint32_t *texts, uint32_t n) {
    uint32_t at = TEXT_LIST;
    for (uint32_t i = 0; i < n; i++, at += 4u) sor2_w32(at, texts[i]);
    sor2_w32(at, 0u);
}

static const uint32_t TEXTS0[] = {0x0223E4u, 0x02240Cu, 0x02241Au, 0x02243Au, 0x022458u, 0x022476u,
                                  0x022492u, 0x0224BAu, 0x0223F8u, 0x02242Au, 0x0224A6u, 0xFFFFFFFFu,
                                  0x0224D8u};
static const uint32_t TEXTS1[] = {0x0224F8u, 0x022520u, 0x022540u, 0x022574u, 0x022594u, 0x0225D0u,
                                  0x0225E8u, 0x0225FAu, 0x02250Cu, 0x02255Au, 0x0225B2u, 0xFFFFFFFFu,
                                  0x022616u};
static const uint32_t TEXTS2[] = {0x02262Eu, 0x02265Eu, 0x022672u, 0x02268Cu, 0x0226B4u, 0x0226C8u,
                                  0x0226DCu, 0x0226F0u, 0x02270Cu, 0x022740u, 0x022646u, 0x0226A0u,
                                  0x022726u, 0xFFFFFFFFu, 0x02274Cu, 0x022760u};
static const uint32_t TEXTS3[] = {0x02277Eu, 0x0227A2u, 0x0227C0u, 0x0227D4u, 0x0227EAu, 0x0227FAu,
                                  0x022790u, 0xFFFFFFFFu, 0x022806u};
static const uint32_t TEXTS4[] = {0x02281Cu, 0x022840u, 0x02285Eu, 0x022882u, 0x0228A2u, 0x0228BEu,
                                  0x0228DAu, 0x022902u, 0x02292Eu, 0x02282Eu, 0x022870u, 0xFFFFFFFFu,
                                  0x02294Cu};
static const uint32_t TEXTS5[] = {0x022962u, 0x02297Eu, 0x02298Au, 0x022996u, 0x0229A2u, 0x0229AEu,
                                  0xFFFFFFFFu, 0x0229BCu};
#define COUNT(a) (uint32_t)(sizeof(a) / sizeof((a)[0]))

/*
 * @routine $0221C0
 *
 * The credits page 0 (the BRA table at $0221C0, by $FF914E): its text
 * pointers (cartridge addresses, $FFFFFFFF between the two columns'
 * lists) to $FF9164 and a 0 long after them. Its caller ($022102) reads
 * no register it leaves (A1 past the 0); so for the other five.
 */
void sor2_ending_texts0(void) { set_texts(TEXTS0, COUNT(TEXTS0)); }

/* @routine $0221C4: page 1. */
void sor2_ending_texts1(void) { set_texts(TEXTS1, COUNT(TEXTS1)); }

/* @routine $0221C8: page 2. */
void sor2_ending_texts2(void) { set_texts(TEXTS2, COUNT(TEXTS2)); }

/* @routine $0221CC: page 3. */
void sor2_ending_texts3(void) { set_texts(TEXTS3, COUNT(TEXTS3)); }

/* @routine $0221D0: page 4. */
void sor2_ending_texts4(void) { set_texts(TEXTS4, COUNT(TEXTS4)); }

/* @routine $0221D4: page 5. */
void sor2_ending_texts5(void) { set_texts(TEXTS5, COUNT(TEXTS5)); }

/*
 * @routine $022EC0
 *
 * Draw the chosen picture: its LZ tiles ($FF9142) unpacked for a DMA to
 * VRAM $1B80 by the VBlank handler ($00F6D0, command $5B800001), 9
 * frames' wait ($001A18 with 8), its LZ map ($FF9146) unpacked to
 * $FFA900 ($0030C0), and the map, $0B + 1 rows of $11 + 1 words plus
 * $22DC, to the plane at command $63940003 ($022F10; interrupts masked
 * around it, left out here). Its caller ($022050) reads no register it
 * leaves.
 */
void sor2_ending_draw_picture(void) {
    sor2_load_graphics(sor2_r32(PIC_TILES), 0x5B800001u);
    sor2_wait_frames(8u);
    (void)sor2_decompress(sor2_r32(PIC_MAP), MAP_BUFFER);
    sor2_story_draw_map(MAP_BUFFER, 0x63940003u, 0x11u, 0x0Bu, 0x22DCu);
}

/* The display on (bit 6 of $FFFDF7 set, $FFFDF6 to the VDP), then the
 * text's per-frame code `handler` at $FF9154 and its counters: $FF913E
 * the cartridge's byte at $000007, $FF913F 0, $FF9150 $FF, $FF9152 8. */
static void start_text(uint32_t handler) {
    sor2_w8(MODE2_COPY + 1u, (uint8_t)(sor2_r8(MODE2_COPY + 1u) | MODE2_DISPLAY));
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
    sor2_w32(TEXT_HANDLER, handler);
    sor2_w8(TEXT_913E, *sor2_data(0x000007u, 1u));
    sor2_w8(TEXT_913F, 0u);
    sor2_w8(TEXT_9150, 0xFFu);
    sor2_w16(TEXT_9152, 8u);
}

/*
 * @routine $022A56
 *
 * The ending's screen: plane B's map ($E000) filled with $0700 words of
 * $E1A8 ($0016C2 with $40000003; interrupts masked around it, left out
 * here), the display on and the text started with its code at $022AA8.
 * Its callers ($022060, $022154) read no register it leaves.
 */
void sor2_ending_screen_on(void) {
    sor2_vdp_fill_words(0x40000003u, 0xE1A8u, 0x06FFu);
    start_text(0x022AA8u);
}

/*
 * @routine $022AB8
 *
 * As $022A56 without the fill: the display on and the text started with
 * its code at $022AEE. Its callers ($0220CA, $022194) read no register it
 * leaves.
 */
void sor2_ending_text_on(void) { start_text(0x022AEEu); }

/*
 * @routine $024590
 *
 * The end's font: the LZ stream at $02FF80 unpacked to $FF0000 ($0030C0),
 * VRAM from $0100 cleared for $80 bytes ($0016F6 with $41000000, $7F),
 * then with the Z80's bus taken ($A11100 = $0100, then wait while bit 0
 * reads set) a VDP DMA of $680 words from $FF4080 to VRAM $0180 (mode 2
 * with DMA enabled, registers 19-23, the command written as two words,
 * $4180 and $0080), mode 2 back, the first word written again by the CPU
 * at $0180, and the bus given back; $FF9032 = $8000.
 * Interrupt masking is left out. Its caller ($022CDC) reads no register
 * it leaves.
 */
void sor2_ending_load_font(void) {
    (void)sor2_decompress(FONT_STREAM, FONT_BUFFER);
    sor2_vram_fill(0x41000000u, 0x007Fu);
    sor2_dev_write(Z80_BUS, 0x0100u, 2u);
    while ((sor2_dev_read(Z80_BUS, 1u) & 0x01u) != 0u) {
    }
    sor2_vdp_ctrl((uint16_t)(sor2_r16(MODE2_COPY) | MODE2_DMA));
    sor2_vdp_ctrl32(0x94069380u);
    sor2_vdp_ctrl32(0x96A09540u);
    sor2_vdp_ctrl(0x977Fu);
    sor2_vdp_ctrl(0x4180u);
    sor2_vdp_ctrl(0x0080u);
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
    sor2_vdp_ctrl32(0x41800000u);
    sor2_vdp_data(sor2_r16(FONT_DMA_SRC));
    sor2_dev_write(Z80_BUS, 0x0000u, 2u);
    sor2_w16(FONT_9032, 0x8000u);
}

/*
 * @routine $02461A
 *
 * The end font's first tile for the character code `c` (D0.W): 8 for 1,
 * else (c - $B1) * 4 + $0C. Its caller ($024672) reads the D0.W returned.
 */
uint16_t sor2_ending_font_tile(uint16_t c) {
    if (c == 1u) return 8u;
    return (uint16_t)((uint16_t)(c - 0xB1u) * 4u + 0x0Cu);
}
