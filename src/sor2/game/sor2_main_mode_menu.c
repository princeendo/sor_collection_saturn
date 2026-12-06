/*
 * The game mode menu (M2.2b): mode $0C of the main loop's table, after
 * the title. Four lines (1 player, 2 players, duel, options) and a cursor
 * object at $FFFA00 that the pads move; start or A, B, C picks the line.
 * Text goes through sor2_draw_text_at; the version register is read
 * through sor2_dev_read; the interrupt masking of the set-up (ORI
 * #$0700,SR) is left out.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    MODE_FLAGS = 0xFFFFFC02u,  /* byte: bit 7 set once the menu is set up */
    MODE_SET_UP = 0x80u,
    SCREEN_MODE = 0xFFFFFC00u, /* word: the main loop's next mode */
    MODE_OPTIONS = 0x0010u,
    MODE_SELECT = 0x0018u,
    CHOICE = 0xFFFFFC18u,      /* word: the line, 0-3 */
    CHOICE_OPTIONS = 3u,
    LOCKED = 0xFFFFFC6Du,      /* byte: nonzero, only 1 player and options */
    FONT_BASE = 0xFFFFFC12u,   /* word: the text's tile base */
    TEXT_LIT = 0x8760u,
    TEXT_DIM = 0xA760u,
    P1_PRESSED = 0xFFFFFC09u,  /* byte: bit 7 start, 5 C (with bit 7, $A0), 1 down, 0 up */
    P2_PRESSED = 0xFFFFFC0Bu,
    CURSOR = 0xFFFFFA00u,      /* the cursor object */
    MODE2_COPY = 0xFFFFFDF6u,  /* word: VDP register 1 as last written */
    MODE2_DISPLAY = 0x40u,
    VERSION = 0xA10001u,
    VERSION_EXPORT = 0x80u,
    TEXT_1P = 0x00744Eu,       /* positioned strings */
    TEXT_2P = 0x00745Cu,
    TEXT_DUEL = 0x00746Au,
    TEXT_BATTLING = 0x007474u, /* a Japanese console's duel */
    TEXT_OPTIONS = 0x007482u,
    COLOURS = 0x00697Eu,       /* 32 colours */
    SOUND_MOVE = 0x0437u,
    SOUND_PICK = 0x0438u,
    SOUND_DONE = 0x0001u,
};

/* The display off or on: bit 6 of $FFFDF7, then $FFFDF6 to the VDP. */
static void display(bool on) {
    const uint8_t low = sor2_r8(MODE2_COPY + 1u);
    sor2_w8(MODE2_COPY + 1u, (uint8_t)(on ? low | MODE2_DISPLAY : low & ~MODE2_DISPLAY));
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
}

/* $00683E, $00692E: the cursor object at $FFFA00, at Y $58 + `line` * $10. */
static void cursor(uint16_t line) {
    sor2_w16(CURSOR + 0x0Au, 0x0780u);
    sor2_w16(CURSOR + 0x0Cu, 0x0096u);
    sor2_w16(CURSOR + 0x10u, 0xFFFFu);
    sor2_w16(CURSOR + 0x0Eu, 0u);
    sor2_w8(CURSOR + 0x1Eu, 0x10u);
    sor2_w16(CURSOR + 0x02u, 0x0070u);
    sor2_w16(CURSOR + 0x06u, 0x0058u);
    sor2_w16(CURSOR + 0x06u, (uint16_t)(sor2_r16(CURSOR + 0x06u) + (uint16_t)(line << 4)));
}

/* $0068D0: the menu's set-up, on the mode's first call: a frame, the
 * display off, $FFFC17 set, $FFFC3F and the line cleared, the VDP
 * registers ($0015F4), the screen ($00164C) and font ($001C40), the
 * objects $FFEF00-$FFFBFF cleared, the colours ($0018D0), the cursor, a
 * frame, the display on and the sound 1 (which the original jumps to). */
static void menu_set_up(void) {
    sor2_wait_frames(0u);
    display(false);
    sor2_w8(0xFFFFFC17u, 0xFFu);
    sor2_w8(0xFFFFFC3Fu, 0u);
    sor2_w16(CHOICE, 0u);
    sor2_vdp_init_regs();
    sor2_clear_screen();
    sor2_load_font();
    for (uint32_t i = 0; i < 0x340u; i++) sor2_w32(0xFFFFEF00u + 4u * i, 0u);
    sor2_fade_palette(COLOURS, 0u, 0u, 0x1Fu);
    cursor(0u);
    sor2_wait_frames(0u);
    display(true);
    sor2_sound_request(SOUND_DONE);
}

/*
 * @routine $00670A
 *
 * The game mode menu, mode $0C's handler, once a frame from the main loop
 * ($000490). On its first call ($FC02 bit 7 clear, then set) the set-up
 * ($0068D0). Then the four lines ($001AF2), the two player lines dimmed
 * ($A760) and the line moved off them when $FFFC6D is set; the duel line
 * reads "BATTLING" on a Japanese console (bit 7 of $A10001 clear). A
 * frame ($001A18). Player 2's start or C ($FFFC0B & $A0) on a line other
 * than 1 player picks it; its down and up (bits 1, 0) move among lines 1-3
 * (down past 3 to 1, up past 1 to 3), each with the sound $0437. Player
 * 1's start or C picks the line; its down and up move among 0-3 (by 3
 * while $FFFC6D is set; down past 3 to 0, up past 0 to 3). Then the
 * cursor. A pick: the sound $0438, 60 frames, the next mode ($FFFC00 =
 * $10, the options, on line 3; else $18, the character select) and the
 * screen faded out ($001884 with A6 = $00697E, D6 = 0, D7 = $1F, D1 = 2,
 * which the original jumps to).
 *
 * The sound driver returns D0 = 0 for $0437, so a press of down that
 * plays it leaves no up bit for the BTST #0 that follows. Its caller
 * reads no register it leaves.
 */
void sor2_mode_menu(void) {
    const uint8_t flags = sor2_r8(MODE_FLAGS);
    sor2_w8(MODE_FLAGS, (uint8_t)(flags | MODE_SET_UP));
    if ((flags & MODE_SET_UP) == 0u) {
        menu_set_up();
        return;
    }
    sor2_w16(FONT_BASE, TEXT_LIT);
    if (sor2_r8(LOCKED) != 0u) {
        sor2_w16(FONT_BASE, TEXT_DIM);
        if (sor2_r16(CHOICE) != CHOICE_OPTIONS) sor2_w16(CHOICE, 0u);
    }
    sor2_draw_text_at(TEXT_2P);
    const bool export = (sor2_dev_read(VERSION, 1u) & VERSION_EXPORT) != 0u;
    sor2_draw_text_at(export ? TEXT_DUEL : TEXT_BATTLING);
    sor2_w16(FONT_BASE, TEXT_LIT);
    sor2_draw_text_at(TEXT_1P);
    sor2_draw_text_at(TEXT_OPTIONS);
    sor2_wait_frames(0u);
    bool pick = (sor2_r8(P2_PRESSED) & 0xA0u) != 0u && sor2_r16(CHOICE) != 0u;
    if (!pick) {
        uint8_t d0 = sor2_r8(P2_PRESSED);
        if ((d0 & 0x02u) != 0u) {
            sor2_sound_request(SOUND_MOVE);
            d0 = 0u;
            sor2_w16(CHOICE, (uint16_t)(sor2_r16(CHOICE) + 1u));
            if (sor2_r16(CHOICE) >= 4u) sor2_w16(CHOICE, 1u);
        }
        if ((d0 & 0x01u) != 0u) {
            sor2_sound_request(SOUND_MOVE);
            sor2_w16(CHOICE, (uint16_t)(sor2_r16(CHOICE) - 1u));
            if ((int16_t)sor2_r16(CHOICE) <= 0) sor2_w16(CHOICE, CHOICE_OPTIONS);
        }
        pick = (sor2_r8(P1_PRESSED) & 0xA0u) != 0u;
    }
    if (!pick) {
        uint8_t d0 = sor2_r8(P1_PRESSED);
        if ((d0 & 0x02u) != 0u) {
            sor2_sound_request(SOUND_MOVE);
            d0 = 0u;
            if (sor2_r8(LOCKED) != 0u) sor2_w16(CHOICE, (uint16_t)(sor2_r16(CHOICE) + 2u));
            sor2_w16(CHOICE, (uint16_t)(sor2_r16(CHOICE) + 1u));
            if (sor2_r16(CHOICE) >= 4u) sor2_w16(CHOICE, 0u);
        }
        if ((d0 & 0x01u) != 0u) {
            sor2_sound_request(SOUND_MOVE);
            if (sor2_r8(LOCKED) != 0u) sor2_w16(CHOICE, (uint16_t)(sor2_r16(CHOICE) - 2u));
            sor2_w16(CHOICE, (uint16_t)(sor2_r16(CHOICE) - 1u));
            if ((sor2_r16(CHOICE) & 0x8000u) != 0u) sor2_w16(CHOICE, CHOICE_OPTIONS);
        }
        cursor(sor2_r16(CHOICE));
        return;
    }
    sor2_sound_request(SOUND_PICK);
    sor2_wait_frames(0x3Bu);
    sor2_w16(SCREEN_MODE, sor2_r16(CHOICE) == CHOICE_OPTIONS ? MODE_OPTIONS : MODE_SELECT);
    sor2_fade_out(COLOURS, 0u, 0x1Fu, 2u);
}
