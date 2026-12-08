/*
 * The ending's credits loop (mode $1C, M2.2c): the frame handler that
 * the main loop calls in the ending, its states (a picture, its caption,
 * the credits pages), the pages' text and the end font's big letters.
 * The pictures, pages' text lists and screen set-up are in
 * sor2_ending_pictures.c.
 */
#include "sor2_game.h"

SOR2_COLD_CODE

enum {
    MODE_FLAGS = 0xFFFFFC02u,  /* byte (the mode word's high byte): bit 7 set once set up */
    SCREEN_MODE = 0xFFFFFC00u, /* word: the next mode */
    FRAME_COUNT = 0xFFFFFC2Au, /* word */
    STATE = 0xFFFFFC44u,       /* word: the loop's state, 0-6 */
    PADS_HELD1 = 0xFFFFFC09u,  /* byte: player 1's pressed buttons */
    PADS_HELD2 = 0xFFFFFC0Bu,  /* byte: player 2's */
    HUD_BASE = 0xFFFFFC12u,    /* word: the text's tile base */
    MODE2_COPY = 0xFFFFFDF6u,  /* word: the mode register 2 write ($81xx) */
    MODE2_DISPLAY = 0x40u,     /* in its low byte: the display on */
    PIC_TILES = 0xFFFF9142u,
    PIC_MAP = 0xFFFF9146u,
    PIC_PALETTE = 0xFFFF914Au, /* long: the picture's colours */
    TIME = 0xFFFF910Eu,        /* word: frames left in this state (the VBlank counts it down) */
    LAST_PICTURE = 0xFFFF9111u, /* byte: nonzero once picture 5 is chosen */
    PICTURE = 0xFFFF9140u,     /* word: the next picture, 0-5 */
    PAGE = 0xFFFF914Eu,        /* word: the next credits page, 0-5 */
    TEXT_LIST = 0xFFFF9164u,   /* longs: the page's text records */
    FONT_9032 = 0xFFFF9032u,   /* word: the big letters' tile base */
    STAGE_NUMBER = 0xFFFFFC6Au, /* word */
    CAPTION_TIME = 0x0078u,
    MODE_STAGE_END = 0x0028u,
    SOUND_ENDING = 0x011Bu,
};

/* The display off: bit 6 of $FFFDF7 cleared, $FFFDF6 to the VDP. */
static void display_off(void) {
    sor2_w8(MODE2_COPY + 1u, (uint8_t)(sor2_r8(MODE2_COPY + 1u) & (uint8_t)~MODE2_DISPLAY));
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
}

/*
 * @routine $02466E
 *
 * One row of the end font's big letters: for each word at `text` (A0) up
 * to a 0 word, its first tile ($02461A) plus $FF9032, and that plus one,
 * to the VDP port `port` (A1; $C00000 from $024634). Its callers
 * ($02464C, $02465E) read no register it leaves (the first restores A0).
 */
void sor2_ending_big_text_row(uint32_t text, uint32_t port) {
    for (;;) {
        const uint16_t c = sor2_be16(sor2_data(text, 2u));
        text += 2u;
        if (c == 0u) return;
        const uint16_t tile = (uint16_t)(sor2_ending_font_tile(c) + sor2_r16(FONT_9032));
        sor2_dev_write(port, tile, 2u);
        sor2_dev_write(port, (uint16_t)(tile + 1u), 2u);
    }
}

/*
 * @routine $024634
 *
 * A line of the end font's big letters from the record `rec` (A0): its
 * first long is the top row's VDP write command, its second the bottom
 * row's, then the letters as words to a 0 word. The top row ($02466E)
 * with $FF9032 as it is, the bottom row with $FF9032 + 2 (restored
 * after). Interrupt masking is left out. Its caller ($022142) reads no
 * register it leaves.
 */
void sor2_ending_big_text(uint32_t rec) {
    sor2_vdp_ctrl32(sor2_be32(sor2_data(rec, 4u)));
    sor2_ending_big_text_row(rec + 8u, 0xC00000u);
    sor2_vdp_ctrl32(sor2_be32(sor2_data(rec + 4u, 4u)));
    sor2_w16(FONT_9032, (uint16_t)(sor2_r16(FONT_9032) + 2u));
    sor2_ending_big_text_row(rec + 8u, 0xC00000u);
    sor2_w16(FONT_9032, (uint16_t)(sor2_r16(FONT_9032) - 2u));
}

/*
 * @routine $0220B6
 *
 * The picture's caption on: the text started ($022AB8). The original
 * first sets D1 = $8008, D6 = $20, D7 = $0F and A6 = $FF914A's long + 2,
 * which neither $022AB8 nor its callers ($02209A, $022C8C, which return
 * to the main loop) read.
 */
void sor2_ending_caption_on(void) { sor2_ending_text_on(); }

/*
 * @inside $0221D8
 *
 * The credits page 6 (case 6 of the BRA table at $0221C0, the code at
 * $0223C8): its three text pointers to $FF9164 and a 0 long after them,
 * with no big letters. Only picture 5 ($022086) asks for it, when
 * $FFFC6A = 8: the difficulty $FFFD04 (0-$0A by 2) the options set,
 * copied at the game's start. A longer ending does not reach it: after
 * picture 5 the ending leaves for mode $28 whatever its length. No route
 * plays the game at that difficulty; the sweeps of $022086's and
 * $0220EA's specs set $FFFC6A = 8 or $FF914E = 6. Its caller ($022102)
 * reads no register it leaves.
 */
static void credits_texts6(void) {
    sor2_w32(TEXT_LIST, 0x0229E2u);
    sor2_w32(TEXT_LIST + 4u, 0x022A06u);
    sor2_w32(TEXT_LIST + 8u, 0x022A2Eu);
    sor2_w32(TEXT_LIST + 12u, 0u);
}

static void credits_page(uint16_t page) {
    switch (page) {
    case 0u: sor2_ending_texts0(); break;
    case 1u: sor2_ending_texts1(); break;
    case 2u: sor2_ending_texts2(); break;
    case 3u: sor2_ending_texts3(); break;
    case 4u: sor2_ending_texts4(); break;
    case 5u: sor2_ending_texts5(); break;
    case 6u: credits_texts6(); break;
    default: sor2_outside_slice(0x0221C0u + 4u * page); break;
    }
}

/*
 * @routine $0220EA
 *
 * The next credits page: page $FF914E (then one more) picks its text
 * list ($0221C0's table), the display off, then the list at $FF9164: up
 * to a negative long, each record's first word to $FFFC12 and the rest
 * as a positioned string ($001AF2); after it, up to a 0 long, each as a
 * line of big letters ($024634). $14 records at most in all (one DBF
 * count over both lists). Unless $FF9111 is set, the screen and text on
 * ($022A56), $FF910E = $21C frames and state 3. Interrupt masking is
 * left out. Its callers ($022EBA, and $0220D0's fall-through) read no
 * register it leaves.
 */
void sor2_ending_next_page(void) {
    const uint16_t page = sor2_r16(PAGE);
    sor2_w16(PAGE, (uint16_t)(page + 1u));
    credits_page(page);
    display_off();
    uint16_t n = 0x13u;
    uint32_t at = TEXT_LIST;
    bool big = false;
    for (;;) {
        uint32_t rec = sor2_r32(at);
        if (!big && (rec & 0x80000000u) != 0u) {
            big = true;
            at += 4u;
            rec = sor2_r32(at);
        }
        if (rec == 0u) break;
        at += 4u;
        if (big) {
            sor2_ending_big_text(rec);
        } else {
            sor2_w16(HUD_BASE, sor2_be16(sor2_data(rec, 2u)));
            sor2_draw_text_at(rec + 2u);
        }
        if (n-- == 0u) break;
    }
    if (sor2_r8(LAST_PICTURE) != 0u) return;
    sor2_ending_screen_on();
    sor2_w16(TIME, 0x021Cu);
    sor2_w16(STATE, 3u);
}

/*
 * @routine $022086
 *
 * The ending's picture 5 (the BRA table at $022072, by $FF9140; the code
 * at $022E86): its LZ tiles, map and colours, $FF910E = $4B0 frames,
 * $FF9111 set, and on stage 8 ($FFFC6A = 8) the next credits page
 * ($0220EA). Its caller ($02204E) reads no register it leaves.
 */
void sor2_ending_picture5(void) {
    sor2_w32(PIC_TILES, 0x02DDB2u);
    sor2_w32(PIC_MAP, 0x02F6D2u);
    sor2_w32(PIC_PALETTE, 0x02F92Eu);
    sor2_w16(TIME, 0x04B0u);
    sor2_w8(LAST_PICTURE, 0xFFu);
    if (sor2_r16(STAGE_NUMBER) == 8u) sor2_ending_next_page();
}

static void choose_picture(uint16_t picture) {
    switch (picture) {
    case 0u: sor2_ending_picture0(); break;
    case 1u: sor2_ending_picture1(); break;
    case 2u: sor2_ending_picture2(); break;
    case 3u: sor2_ending_picture3(); break;
    case 4u: sor2_ending_picture4(); break;
    case 5u: sor2_ending_picture5(); break;
    default: sor2_outside_slice(0x022072u + 4u * picture); break;
    }
}

/* The ending set up (bit 7 of $FFFC02 was clear): display off, the VDP's
 * registers, the screen cleared, the font, the end's font, the loop's
 * variables, 16 words of $FFFF to VRAM $3500, the font again, two
 * palettes and the ending's music. */
static void ending_start(void) {
    display_off();
    sor2_vdp_init_regs();
    sor2_clear_screen();
    sor2_load_font();
    sor2_w16(0xFFFFFC22u, 0u);
    sor2_w16(0xFFFFFC26u, 0u);
    sor2_ending_load_font();
    sor2_w8(0xFFFFFC17u, 0u);
    sor2_w8(LAST_PICTURE, 0u);
    sor2_w8(0xFFFF9150u, 0u);
    sor2_w8(0xFFFF9151u, 0u);
    sor2_w8(0xFFFF910Cu, 0xFFu);
    sor2_w16(STATE, 0u);
    sor2_w16(PICTURE, 0u);
    sor2_w16(TIME, 0u);
    sor2_w16(PAGE, 0u);
    sor2_w8(0xFFFF913Eu, 0u);
    sor2_w8(0xFFFF910Du, 0u);
    sor2_w16(0xFFFF9104u, 0u);
    sor2_w16(0xFFFF9106u, 0u);
    sor2_vdp_ctrl32(0x75000000u);
    for (unsigned i = 0; i < 16u; i++) sor2_vdp_data(0xFFFFu);
    sor2_load_font();
    sor2_load_palette(0x022D7Au);
    sor2_load_palette(0x022D9Cu);
    sor2_sound_request(SOUND_ENDING);
}

/*
 * @routine $021FD4
 *
 * The ending's frame handler (mode $1C, from the main loop's table). The
 * first call (bit 7 of $FFFC02 clear; it is set) sets the ending up and
 * returns with no frame wait. Later calls count $FFFC2A, wait a frame
 * ($001A18 with 0) and run state $FFFC44 (the BRA table at $021FFA);
 * $FF910E is the frames left, which each state waits on:
 *  0: the display off, planes B and A cleared, picture $FF9140 chosen
 *     ($022072's table) and drawn ($022EC0), its colours ($001808 from
 *     $FF914A), the screen on ($022A56), state 1, the next picture;
 *  1: after the last picture ($FF9111) state 4; else its caption
 *     ($0220B6), $78 frames, state 2;
 *  2: plane B cleared and the next credits page ($0220EA, fallen into);
 *  3: the caption on, $78 frames; after page 4 state 5, else state 0;
 *  4: from $474 frames left down, at 0 or a button pressed ($FFFC09 |
 *     $FFFC0B, bits 4-7): the caption, state 6, $78 frames;
 *  5: planes B and A cleared, state 2;
 *  6: at 0, mode $28 next and state 0.
 * Interrupt masking is left out. The main loop reads no register it
 * leaves.
 */
void sor2_ending_frame(void) {
    const uint8_t flags = sor2_r8(MODE_FLAGS);
    sor2_w8(MODE_FLAGS, (uint8_t)(flags | 0x80u));
    if ((flags & 0x80u) == 0u) {
        ending_start();
        return;
    }
    sor2_w16(FRAME_COUNT, (uint16_t)(sor2_r16(FRAME_COUNT) + 1u));
    sor2_wait_frames(0u);
    const uint16_t state = sor2_r16(STATE);
    switch (state) {
    case 0u:
        if (sor2_r16(TIME) != 0u) return;
        display_off();
        sor2_clear_plane_b();
        sor2_clear_plane_a();
        choose_picture(sor2_r16(PICTURE));
        sor2_ending_draw_picture();
        sor2_load_palette(sor2_r32(PIC_PALETTE));
        sor2_ending_screen_on();
        sor2_w16(STATE, 1u);
        sor2_w16(PICTURE, (uint16_t)(sor2_r16(PICTURE) + 1u));
        return;
    case 1u:
        if (sor2_r8(LAST_PICTURE) != 0u) {
            sor2_w16(STATE, 4u);
            return;
        }
        if (sor2_r16(TIME) != 0u) return;
        sor2_ending_caption_on();
        sor2_w16(TIME, CAPTION_TIME);
        sor2_w16(STATE, 2u);
        return;
    case 2u:
        if (sor2_r16(TIME) != 0u) return;
        sor2_clear_plane_b();
        sor2_ending_next_page();
        return;
    case 3u:
        if (sor2_r16(TIME) != 0u) return;
        sor2_ending_text_on();
        sor2_w16(TIME, CAPTION_TIME);
        if (sor2_r16(PAGE) == 4u) {
            sor2_w16(TIME, CAPTION_TIME);
            sor2_w16(STATE, 5u);
        } else {
            sor2_w16(STATE, 0u);
        }
        return;
    case 4u:
        if ((int16_t)sor2_r16(TIME) >= 0x0474) return;
        if (sor2_r16(TIME) != 0u &&
            ((sor2_r8(PADS_HELD1) | sor2_r8(PADS_HELD2)) & 0xF0u) == 0u)
            return;
        sor2_ending_caption_on();
        sor2_w16(STATE, 6u);
        sor2_w16(TIME, CAPTION_TIME);
        return;
    case 5u:
        if (sor2_r16(TIME) != 0u) return;
        sor2_clear_plane_b();
        sor2_clear_plane_a();
        sor2_w16(STATE, 2u);
        return;
    case 6u:
        if (sor2_r16(TIME) != 0u) return;
        sor2_w16(SCREEN_MODE, MODE_STAGE_END);
        sor2_w16(STATE, 0u);
        return;
    default:
        sor2_outside_slice(0x021FFAu + (uint32_t)(uint16_t)(state * 4u));
        return;
    }
}
