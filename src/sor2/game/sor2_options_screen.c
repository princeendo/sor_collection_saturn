/*
 * The options screen (M2.2c): mode $10 of the main loop's table, from the
 * game mode menu. Seven lines (difficulty, lives, music, sound effects,
 * voices, a sixth line only when $FFA902 is set, exit); the pads move
 * the cursor $FFA900 and change the line's setting. The interrupt
 * masking of the set-up (ORI #$0700,SR at $00FC16) is left out.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    MODE_FLAGS = 0xFFFFFC02u,  /* byte: bit 7 set once the screen is set up */
    MODE_SET_UP = 0x80u,
    SCREEN_MODE = 0xFFFFFC00u, /* word: the main loop's next mode */
    MODE_MENU = 0x000Cu,
    P1_PRESSED = 0xFFFFFC09u,  /* byte: 7 start, 6 A, 5 C, 4 B, 3 right, 2 left, 1 down, 0 up */
    P2_PRESSED = 0xFFFFFC0Bu,
    P2_HELD = 0xFFFFFC0Au,     /* byte: player 2's buttons held, as the pressed bits */
    CURSOR = 0xFFFFA900u,      /* word: the line, 0-6 */
    EXTRA = 0xFFFFA902u,       /* word: nonzero shows the sixth line */
    LAST_LINE = 6u,
    EXTRA_LINE = 5u,
    LEVEL = 0xFFFFFD04u,       /* word: the difficulty, 0-$0A by 2 */
    LIVES = 0xFFFFFD06u,       /* word: 0 up to 4 (8 with $FFA902) */
    MUSIC = 0xFFFFFD08u,       /* word: 0-$19 */
    EFFECT = 0xFFFFFD0Au,      /* word: 0-$31 */
    VOICE = 0xFFFFFD0Cu,       /* word: 0-$34 */
    SIXTH = 0xFFFFFD0Eu,       /* word: 0-7 */
    MODE2_COPY = 0xFFFFFDF6u,  /* word: VDP register 1 as last written */
    MODE2_DISPLAY = 0x40u,
    COLOURS = 0x00FEFEu,       /* 64 colours */
    SOUND_STOP = 0x0000u,
    SOUND_MOVE = 0x0437u,
    BTN_UP = 0x01u,
    BTN_DOWN = 0x02u,
    BTN_LEFT = 0x04u,
    BTN_RIGHT = 0x08u,
    BTN_B = 0x10u,
    BTN_C = 0x20u,
    BTN_A = 0x40u,
    BTN_START = 0x80u,
};

bool g_sor2_all_levels;

static uint8_t pressed(void) { return (uint8_t)(sor2_r8(P1_PRESSED) | sor2_r8(P2_PRESSED)); }

/* $00F914: the sounds 0 and $0437, then as $00F92C. */
static void moved(void);
/* $00F92C: the screen drawn ($00FC9E) and a frame. */
static void redraw(void) {
    sor2_options_draw();
    sor2_wait_frames(1u);
}
static void moved(void) {
    sor2_sound_request(SOUND_STOP);
    sor2_sound_request(SOUND_MOVE);
    redraw();
}

/* $00F854: back to the game mode menu: the screen faded out ($001884), the
 * sound 0 and four frames. */
static void leave(void) {
    sor2_w16(SCREEN_MODE, MODE_MENU);
    sor2_fade_out(COLOURS, 0u, 0x3Fu, 2u);
    sor2_sound_request(SOUND_STOP);
    sor2_wait_frames(3u);
}

/* $00F95E, $00F98A: the difficulty up or down by 2, wrapping in 0-$0A;
 * without $FFA902 or g_sor2_all_levels, 0 and $0A are passed over. */
static void level_step(bool up) {
    for (;;) {
        if (up) {
            sor2_w16(LEVEL, (uint16_t)(sor2_r16(LEVEL) + 2u));
            if (sor2_r16(LEVEL) > 0x0Au) sor2_w16(LEVEL, 0u);
        } else {
            sor2_w16(LEVEL, (uint16_t)(sor2_r16(LEVEL) - 2u));
            if ((sor2_r16(LEVEL) & 0x8000u) != 0u) sor2_w16(LEVEL, 0x0Au);
        }
        if (sor2_r16(EXTRA) != 0u || g_sor2_all_levels) break;
        if (sor2_r16(LEVEL) != 0x0Au && sor2_r16(LEVEL) != 0u) break;
    }
    moved();
}

/* A setting's step up or down, wrapping in 0-`top`. */
static void step(uint32_t at, bool up, uint16_t top) {
    if (up) {
        sor2_w16(at, (uint16_t)(sor2_r16(at) + 1u));
        if (sor2_r16(at) > top) sor2_w16(at, 0u);
    } else {
        sor2_w16(at, (uint16_t)(sor2_r16(at) - 1u));
        if ((sor2_r16(at) & 0x8000u) != 0u) sor2_w16(at, top);
    }
}

/* $00FA5A, $00FAE2, $00FB6A: the sound 0, the line's sound and 8 frames. */
static void play(uint16_t request) {
    sor2_sound_request(SOUND_STOP);
    sor2_sound_request(request);
    sor2_wait_frames(7u);
}

/* $00F93C, $00F9B4, $00FA0A, $00FA92, $00FB1A, $00FB92, $00FBDC: the
 * cursor's line, by the pressed buttons `b` (each line tests them in its
 * own order). */
static void line(uint16_t cursor) {
    const uint8_t b = pressed();
    switch (cursor) {
    case 0u: /* $00F93C: the difficulty */
        if ((b & BTN_RIGHT) != 0u) {
            level_step(true);
        } else if ((b & BTN_B) != 0u) {
            level_step(false);
        } else if ((b & BTN_C) != 0u) {
            level_step(true);
        } else if ((b & BTN_LEFT) != 0u) {
            level_step(false);
        }
        return;
    case 1u: { /* $00F9B4: the lives, 0-4 (0-8 with $FFA902) */
        const uint16_t top = sor2_r16(EXTRA) != 0u ? 8u : 4u;
        bool up;
        if ((b & BTN_RIGHT) != 0u) {
            up = true;
        } else if ((b & BTN_B) != 0u) {
            up = false;
        } else if ((b & BTN_C) != 0u) {
            up = true;
        } else if ((b & BTN_LEFT) != 0u) {
            up = false;
        } else {
            return;
        }
        step(LIVES, up, top);
        moved();
        return;
    }
    case 2u: /* $00FA0A: the music; A plays it */
    case 3u: /* $00FA92: the sound effects */
    case 4u: { /* $00FB1A: the voices */
        static const uint32_t at[3] = {MUSIC, EFFECT, VOICE};
        static const uint16_t top[3] = {0x19u, 0x31u, 0x34u};
        const unsigned i = (unsigned)(cursor - 2u);
        bool up;
        if ((b & BTN_RIGHT) != 0u) {
            up = true;
        } else if ((b & BTN_LEFT) != 0u) {
            up = false;
        } else if ((b & BTN_A) != 0u) {
            uint16_t v = sor2_r16(at[i]);
            if (cursor == 2u) {
                if (v > 0x0Bu) {
                    v = (uint16_t)(v + 1u);
                    if (v > 0x0Fu) v = (uint16_t)(v + 1u);
                }
                v = (uint16_t)(v + 0x0100u);
            } else if (cursor == 3u) {
                if (v > 0x2Bu) {
                    v = (uint16_t)(v + 4u);
                    if (v > 0x34u) v = (uint16_t)(v + 1u);
                }
                v = (uint16_t)(v + 0x0420u);
            } else {
                v = (uint16_t)(v + 0x0200u);
            }
            play(v);
            return;
        } else if ((b & BTN_B) != 0u) {
            up = false;
        } else if ((b & BTN_C) != 0u) {
            up = true;
        } else {
            return;
        }
        step(at[i], up, top[i]);
        redraw();
        return;
    }
    case 5u: /* $00FB92: the sixth line, 0-7 */
        if ((b & BTN_RIGHT) != 0u) {
            step(SIXTH, true, 7u);
        } else if ((b & BTN_LEFT) != 0u) {
            step(SIXTH, false, 7u);
        } else if ((b & BTN_B) != 0u) {
            step(SIXTH, false, 7u);
        } else if ((b & BTN_C) != 0u) {
            step(SIXTH, true, 7u);
        } else {
            return;
        }
        moved();
        return;
    case 6u: /* $00FBDC: exit with A, B or C */
        if ((b & (BTN_A | BTN_B | BTN_C)) != 0u) leave();
        return;
    default: { /* past the table at $00F906: its words point into other code */
        const uint32_t at = 0x00F906u + (uint32_t)(int32_t)(int16_t)(uint16_t)(cursor * 2u);
        sor2_outside_slice(at + (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(at, 2u)));
        return;
    }
    }
}

/* $00FBFE: the screen's set-up, on the mode's first call: a frame, the
 * display off, $FFFC17 and $FFFC3F cleared, $FFFC1A-$FFFC29 cleared, the
 * objects $FFEF00-$FFFBFF cleared, the VDP registers ($0015F4), VRAM's
 * tables ($001666) and the font ($001C40); the cursor on line 0; the
 * sixth line shown ($FFA902 + 1) when player 2 holds A and B but not C,
 * else hidden with its value 0; the screen drawn and faded in ($001824). */
static void set_up(void) {
    sor2_wait_frames(0u);
    sor2_w8(MODE2_COPY + 1u, (uint8_t)(sor2_r8(MODE2_COPY + 1u) & ~MODE2_DISPLAY));
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
    sor2_w8(0xFFFFFC17u, 0u);
    sor2_w8(0xFFFFFC3Fu, 0u);
    for (uint32_t a = 0xFFFFFC1Au; a < 0xFFFFFC2Au; a += 4u) sor2_w32(a, 0u);
    for (uint32_t i = 0; i < 0x340u; i++) sor2_w32(0xFFFFEF00u + 4u * i, 0u);
    sor2_vdp_init_regs();
    sor2_clear_vram();
    sor2_load_font();
    sor2_w16(CURSOR, 0u);
    const uint8_t held = sor2_r8(P2_HELD);
    if ((held & BTN_A) != 0u && (held & BTN_B) != 0u && (held & BTN_C) == 0u) {
        sor2_w16(EXTRA, (uint16_t)(sor2_r16(EXTRA) + 1u));
    } else {
        sor2_w16(EXTRA, 0u);
        sor2_w16(SIXTH, 0u);
    }
    sor2_options_draw();
    sor2_fade_in(COLOURS, 0u, 0x3Fu, 4u);
}

/*
 * @routine $00F830
 *
 * The options screen, mode $10's handler, once a frame from the main loop
 * ($000490). On its first call ($FC02 bit 7 clear, then set) the set-up
 * ($00FBFE). Then a frame ($001A18), and the buttons both players pressed
 * ($FFFC09 | $FFFC0B): start leaves for the game mode menu ($FFFC00 =
 * $0C; the screen faded out, $001884 with A6 = $00FEFE, D6 = 0, D7 = $3F,
 * D1 = 2; the sound 0; four frames). Up and down move the cursor $FFA900
 * through lines 0-6 (wrapping; line 5 passed over while $FFA902 is 0),
 * with the sounds 0 and $0437, the screen drawn ($00FC9E) and a frame.
 * Otherwise the cursor's line from the table at $00F906 (line()). Its
 * caller reads no register it leaves.
 */
void sor2_options_screen(void) {
    const uint8_t flags = sor2_r8(MODE_FLAGS);
    sor2_w8(MODE_FLAGS, (uint8_t)(flags | MODE_SET_UP));
    if ((flags & MODE_SET_UP) == 0u) {
        set_up();
        return;
    }
    sor2_wait_frames(0u);
    if ((pressed() & BTN_START) != 0u) {
        leave();
        return;
    }
    if ((pressed() & BTN_UP) != 0u) {
        do {
            sor2_w16(CURSOR, (uint16_t)(sor2_r16(CURSOR) - 1u));
            if ((sor2_r16(CURSOR) & 0x8000u) != 0u) {
                sor2_w16(CURSOR, LAST_LINE);
                break;
            }
        } while (sor2_r16(EXTRA) == 0u && sor2_r16(CURSOR) == EXTRA_LINE);
        moved();
        return;
    }
    if ((pressed() & BTN_DOWN) != 0u) {
        do {
            sor2_w16(CURSOR, (uint16_t)(sor2_r16(CURSOR) + 1u));
            if (sor2_r16(CURSOR) >= 7u) {
                sor2_w16(CURSOR, 0u);
                break;
            }
        } while (sor2_r16(EXTRA) == 0u && sor2_r16(CURSOR) == EXTRA_LINE);
        moved();
        return;
    }
    line(sor2_r16(CURSOR));
}
