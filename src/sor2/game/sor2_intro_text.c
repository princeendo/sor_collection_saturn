/*
 * The attract intro's story text (M2.2b), typed a character at a time:
 * each new character is drawn with the $C000 tiles (palette 2) and a
 * short fade in of the story's colours, then drawn again with the $E000
 * tiles (palette 3) on the fade's last frame. The version register ($A10001 bit
 * 7, through sor2_dev_read) picks the export text (one byte a character,
 * the font's tiles) or the Japanese (one word a character, drawn by the
 * kanji writer $0242BE, which the US slice never runs:
 * sor2_outside_slice).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    IO_VERSION = 0xA10001u,       /* bit 7: an export console */
    EXPORT = 0x80u,

    TEXT_LINE_NO = 0xFFFF9010u,   /* word: the line being typed */
    TEXT_TABLE = 0xFFFF9040u,     /* long: words, each an offset from itself to a line */
    TEXT_CHAR = 0xFFFF9036u,      /* word: the next character's index; -1 at a line's end */
    TEXT_COLUMN = 0xFFFF9034u,    /* byte: the next character's column */
    TEXT_CHAR_SIZE = 0xFFFF9044u, /* byte: bytes a character (1 export, 2 Japanese) */
    TEXT_TILES = 0xFFFF9032u,     /* word: the characters' palette and tile base */
    TILES_NEW = 0xC000u,          /* palette 2: a character as it comes */
    TILES_SET = 0xE000u,          /* palette 3: once its fade is done */
    TEXT_PLANE = 0xC000u,         /* plane A in VRAM */
    PLANE_ROW = 0x80u,            /* bytes a plane row */
    KANJI_WRITER = 0x0242BEu,

    TYPE_TIMER = 0xFFFF9038u,     /* word: frames to the next character */
    EXPORT_FRAMES = 7u,           /* frames a character */
    JAPANESE_FRAMES = 0x0Bu,
    FADE_IN_FRAMES = 0xFFFF9104u, /* word ($023864) */
    EXPORT_FADE = 6u,
    JAPANESE_FADE = 0x0Au,
    FADE_IN_LEVEL = 0xFFFF910Au,  /* word */
    STORY_SRC = 0xFFFF911Au,      /* long: the colours faded */
    STORY_COUNT = 0xFFFF911Eu,    /* word: colours - 1 */
    STORY_COLOURS = 0x00A5E2u,
    STORY_COLOUR_COUNT = 0x0Eu,
};

static bool export_console(void) { return (sor2_dev_read(IO_VERSION, 1u) & EXPORT) != 0u; }

/*
 * @routine $024028
 *
 * Draw the next character of line $FF9010 (the table at $FF9040) on the
 * text row `row` (D0.W; $024016 wraps it below the first line): at the
 * line's first character ($FF9036 0) its column $FF9034 is the line's
 * indent ($02422A); the character goes to plane A at the column ($C000 +
 * row * $80 + column * 2), through $024456 on an export console, else
 * through the kanji writer (outside the slice); then the column moves on
 * by $FF9044 and $FF9036 goes up. At the line's end (a zero character)
 * the line $FF9010 goes up and $FF9036 is -1. Its callers ($023FAA,
 * $024004) read no register.
 */
void sor2_story_put_next_char(uint16_t row) {
    const uint16_t text_row = sor2_story_text_row(row);
    uint32_t str = sor2_r32(TEXT_TABLE) + (uint32_t)(int32_t)(int16_t)(uint16_t)(sor2_r16(TEXT_LINE_NO) * 2u);
    str += (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(str, 2u));
    const uint16_t index = sor2_r16(TEXT_CHAR);
    if (index == 0u) {
        sor2_w8(TEXT_COLUMN, (uint8_t)sor2_story_text_indent(str));
    } else {
        str += (uint32_t)(int32_t)(int16_t)(uint16_t)(index * sor2_r8(TEXT_CHAR_SIZE));
    }
    const uint16_t vram = (uint16_t)(TEXT_PLANE + 2u * sor2_r8(TEXT_COLUMN) + (uint16_t)(text_row * PLANE_ROW));
    if (export_console()) {
        const uint8_t c = *sor2_data(str, 1u);
        if (c == 0u) goto line_end;
        sor2_story_put_char(c, vram);
    } else {
        if (sor2_be16(sor2_data(str, 2u)) == 0u) goto line_end;
        sor2_outside_slice(KANJI_WRITER);
    }
    sor2_w8(TEXT_COLUMN, (uint8_t)(sor2_r8(TEXT_COLUMN) + sor2_r8(TEXT_CHAR_SIZE)));
    sor2_w16(TEXT_CHAR, (uint16_t)(sor2_r16(TEXT_CHAR) + 1u));
    return;
line_end:
    sor2_w16(TEXT_LINE_NO, (uint16_t)(sor2_r16(TEXT_LINE_NO) + 1u));
    sor2_w16(TEXT_CHAR, 0xFFFFu);
}

/*
 * @routine $023F70
 *
 * One frame of typing on text row `row` (D0.W). A line's first character
 * ($FF9036 0), and each next one when the timer $FF9038 runs out, starts
 * a step: the timer is 7 frames (Japanese 11), a fade in of the story's
 * colours over 6 frames (10) is set ($FF9104, $FF911A, $FF911E, $FF910A)
 * and the next character is drawn with the $C000 tiles ($024028). On the
 * fade's last frame ($FF9104 1) that character is drawn again with the
 * $E000 tiles (the column and $FF9036 stepped back first). Past a line's
 * end ($FF9036 negative), or when the line goes on, the story's palette
 * record is loaded ($02453E) once the fade is done ($FF9104 0). Its
 * callers ($023B58, $023B8C, $023C6C) read no register.
 */
void sor2_story_type_text(uint16_t row) {
    const uint16_t index = sor2_r16(TEXT_CHAR);
    if ((int16_t)index >= 0) {
        bool step = index == 0u;
        if (!step) {
            const uint16_t t = (uint16_t)(sor2_r16(TYPE_TIMER) - 1u);
            sor2_w16(TYPE_TIMER, t);
            step = t == 0u;
        }
        if (step) {
            const bool overseas = export_console();
            sor2_w16(TYPE_TIMER, overseas ? EXPORT_FRAMES : JAPANESE_FRAMES);
            sor2_w16(FADE_IN_FRAMES, overseas ? EXPORT_FADE : JAPANESE_FADE);
            sor2_w32(STORY_SRC, STORY_COLOURS);
            sor2_w16(STORY_COUNT, STORY_COLOUR_COUNT);
            sor2_w16(FADE_IN_LEVEL, 0u);
            sor2_w16(TEXT_TILES, TILES_NEW);
            sor2_story_put_next_char(row);
            return;
        }
        if (sor2_r16(FADE_IN_FRAMES) == 1u) {
            sor2_w8(TEXT_COLUMN, (uint8_t)(sor2_r8(TEXT_COLUMN) - sor2_r8(TEXT_CHAR_SIZE)));
            sor2_w16(TEXT_CHAR, (uint16_t)(sor2_r16(TEXT_CHAR) - 1u));
            sor2_w16(TEXT_TILES, TILES_SET);
            sor2_story_put_next_char(row);
            if ((int16_t)sor2_r16(TEXT_CHAR) < 0) return;
        }
    }
    if (sor2_r16(FADE_IN_FRAMES) == 0u) sor2_story_palette();
}

enum {
    TEXT_FRAMES = 0xFFFF9014u,    /* word: frames in the step */
    TEXT_STEP = 0xFFFF9012u,      /* word: the step (0-4) */
    TILE_BASE = 0xFFFFFC12u,      /* word: the font's tile base */
    FADE_OUT_FRAMES = 0xFFFF9106u,
    EXPORT_TEXT = 0x02496Eu,      /* the export text's line table */
    EXPORT_TILE_BASE = 0x0760u,
    JAPANESE_TEXT = 0x024682u,    /* the Japanese text's line table, two bytes a character */
    KANJI_STREAM = 0x02F950u,     /* LZ: the kanji font */
    KANA_STREAM = 0x02FF80u,      /* LZ: the font the end also uses */
    STORY_BUFFER = 0xFFFF0000u,
    FIRST_ROW_EXPORT = 0x18u,     /* the first line's text row */
    FIRST_ROW_JAPANESE = 0x15u,
    TEXT_WAIT = 0x3Cu,            /* frames before the later lines */
    TEXT_END_LINE = 4u,           /* step 2 types lines 1-3 */
    STEP3_END_LINE = 6u,          /* step 3 types lines 4 and 5 */
    TEXT_DONE = 0xFFFF9045u,      /* byte: bit 0 set while step 3 waits */
    FADE_OUT_LEVEL = 0xFFFF9108u, /* word */
    LINES_FADE_FRAMES = 0x0Bu,       /* a page's lines faded out: frames */
    LINES_FADE_LEVEL = 7u,
    STEP2_FADE_FRAME = 0x0396u,   /* step 2's page: the colours flash */
    STEP2_REDRAW_FRAME = 0x0397u, /* its lines rewritten whole */
    STEP2_END_FRAME = 0x03A2u,    /* the next step */
    STEP3_FADE_FRAME = 0x024Cu,
    STEP3_REDRAW_FRAME = 0x024Du,
    STEP3_END_FRAME = 0x0258u,
    PALETTE_LINE2 = 0xFFFFEC42u,  /* the palette buffer's line 2, colour 1 */
    JAPANESE_COLOURS = 0x02458Cu, /* a $001808 palette record */
};

/*
 * @inside $02456A
 *
 * A page's colours flash: on an export console the story's colours into
 * palette line 2 ($023A48 with $FFEC42), else the palette record at
 * $02458C ($001808). Steps 2 and 3 ($023BC0, $023CB2) jump here.
 */
static void text_page_colours(void) {
    if (export_console()) {
        sor2_story_copy_colours(PALETTE_LINE2);
    } else {
        sor2_load_palette(JAPANESE_COLOURS);
    }
}

/* $023BC6, $023CD0: a page's lines rewritten whole with the $C000 tiles:
 * $FF9010 goes back `back` lines and each line up to `end` is written
 * ($0240B8) on text row (line - `first`) * 3 + 4; then the story's
 * colours fade out over 11 frames ($FF911A, $FF911E, $FF9106, $FF9108). */
static void text_page_redraw(uint16_t back, uint16_t first, uint16_t end) {
    sor2_w16(TEXT_LINE_NO, (uint16_t)(sor2_r16(TEXT_LINE_NO) - back));
    sor2_w16(TEXT_TILES, TILES_NEW);
    do {
        const uint16_t line = sor2_r16(TEXT_LINE_NO);
        sor2_story_put_line((uint16_t)((uint16_t)(line - first) * 3u + 4u), line);
        sor2_w16(TEXT_LINE_NO, (uint16_t)(sor2_r16(TEXT_LINE_NO) + 1u));
    } while (sor2_r16(TEXT_LINE_NO) != end);
    sor2_w32(STORY_SRC, STORY_COLOURS);
    sor2_w16(STORY_COUNT, STORY_COLOUR_COUNT);
    sor2_w16(FADE_OUT_FRAMES, LINES_FADE_FRAMES);
    sor2_w16(FADE_OUT_LEVEL, LINES_FADE_LEVEL);
}

/* $023C1C, $023D26: the next step, its counts cleared; plane A and the
 * text's map cleared ($0016E0, $02449A; interrupt masking left out), or,
 * when the step wraps to 0, the story's palette ($02453E). */
static void text_next_step(void) {
    sor2_w16(TEXT_CHAR, 0u);
    sor2_w16(TEXT_FRAMES, 0u);
    const uint16_t step = (uint16_t)(sor2_r16(TEXT_STEP) + 1u);
    sor2_w16(TEXT_STEP, step);
    if (step == 0u) {
        sor2_story_palette();
        return;
    }
    sor2_clear_plane_a();
    sor2_story_text_clear();
}

/* $023BA2: step 2 once its lines are typed: at frame $396 the colours
 * flash, at $397 the lines rewritten, from $3A2 the next step. */
static void text_step2_page(void) {
    const uint16_t frames = sor2_r16(TEXT_FRAMES);
    if ((int16_t)frames >= (int16_t)STEP2_END_FRAME) {
        text_next_step();
    } else if (frames == STEP2_REDRAW_FRAME) {
        text_page_redraw(3u, 1u, TEXT_END_LINE);
    } else if (frames == STEP2_FADE_FRAME) {
        text_page_colours();
    }
}

/* $023C46: step 3. Before frame $3C, $FF9045 set; then lines 4 and 5
 * typed on rows 4 and 7 ($023F70), a line's end cleared to 0 with
 * $FF9045 set again. Once typed, bit 0 of $FF9045 taken (cleared): when
 * it was set, the story's palette ($02453E) and the fade counts $FF911E,
 * $FF9104, $FF910A cleared; else at frame $24C the
 * colours flash, at $24D the lines rewritten, from $258 the next step. */
static void text_step3(void) {
    if ((int16_t)sor2_r16(TEXT_FRAMES) < (int16_t)TEXT_WAIT) {
        sor2_w8(TEXT_DONE, 1u);
        return;
    }
    if (sor2_r16(TEXT_LINE_NO) != STEP3_END_LINE) {
        sor2_story_type_text((uint16_t)((uint16_t)(sor2_r16(TEXT_LINE_NO) - 4u) * 3u + 4u));
        if ((int16_t)sor2_r16(TEXT_CHAR) >= 0) return;
        sor2_w16(TEXT_CHAR, 0u);
        sor2_w8(TEXT_DONE, 1u);
        return;
    }
    const uint8_t done = sor2_r8(TEXT_DONE); /* BCLR #0 */
    sor2_w8(TEXT_DONE, (uint8_t)(done & ~0x01u));
    if ((done & 0x01u) != 0u) {
        sor2_story_palette();
        sor2_w16(STORY_COUNT, 0u);
        sor2_w16(FADE_IN_FRAMES, 0u);
        sor2_w16(FADE_IN_LEVEL, 0u);
        return;
    }
    const uint16_t frames = sor2_r16(TEXT_FRAMES);
    if ((int16_t)frames >= (int16_t)STEP3_END_FRAME) {
        text_next_step();
    } else if (frames == STEP3_REDRAW_FRAME) {
        text_page_redraw(2u, 4u, STEP3_END_LINE);
    } else if (frames == STEP3_FADE_FRAME) {
        text_page_colours();
    }
}

enum {
    SCROLL_A = 0xFFFF9004u,       /* words: the three scroll layers' whole parts */
    SCROLL_B = 0xFFFF9008u,
    SCROLL_C = 0xFFFF900Cu,
    STEP4_WAIT = 0x78u,           /* frames before the roll; at it the palette */
    TILES_DIM = 0xE000u,
};

/* Step 4's roll, export and Japanese: a text row's height in scroll
 * units, the frame it stops at, the last line, the row blanked and the
 * lines and row of the third layer. */
typedef struct {
    uint16_t height, end_frame, last_line, clear_row, back, third_row;
} text_roll_t;
static const text_roll_t k_roll_export = {0x10u, 0x06C2u, 0x1Bu, 0x0Du, 5u, 0x0Eu};
static const text_roll_t k_roll_japanese = {0x18u, 0x07BCu, 0x18u, 0x0Eu, 3u, 0x0Fu};

/* $023D50: step 4, the text rolling up. Before frame $78 nothing; at it
 * the story's palette ($02453E). Then until the end frame, the scroll
 * steps ($023ABE) and, while the line $FF9010 is at most the last, the
 * first layer that has moved a row's height is moved back one and acts:
 * the first, a fade in, the next line on row $17 and row $D (Japanese
 * $E) blanked ($0240B8, $0240FC), and the line count up; the second,
 * the line before on row $16 in the $E000 tiles (none at line 0); the
 * third, a fade out and the line `back` before on row $E ($F) once it
 * is at least 6. Export and Japanese consoles differ only in those
 * numbers ($023DAE, $023D6A). */
static void text_step4(void) {
    const uint16_t frames = sor2_r16(TEXT_FRAMES);
    if ((int16_t)frames < (int16_t)STEP4_WAIT) return;
    if (frames == STEP4_WAIT) {
        sor2_story_palette();
        return;
    }
    const text_roll_t *r = export_console() ? &k_roll_export : &k_roll_japanese;
    if ((int16_t)sor2_r16(TEXT_FRAMES) >= (int16_t)r->end_frame) return;
    sor2_attract_scroll_step();
    if ((int16_t)sor2_r16(TEXT_LINE_NO) > (int16_t)r->last_line) return;
    if ((int16_t)sor2_r16(SCROLL_A) >= (int16_t)r->height) {
        sor2_w16(SCROLL_A, (uint16_t)(sor2_r16(SCROLL_A) - r->height));
        sor2_w32(STORY_SRC, STORY_COLOURS);
        sor2_w16(STORY_COUNT, STORY_COLOUR_COUNT);
        sor2_w16(FADE_IN_FRAMES, LINES_FADE_FRAMES);
        sor2_w16(FADE_IN_LEVEL, 0u);
        const uint16_t line = sor2_r16(TEXT_LINE_NO);
        sor2_w16(TEXT_TILES, TILES_NEW);
        sor2_story_put_line(0x17u, line);
        sor2_story_clear_row(r->clear_row);
        sor2_w16(TEXT_LINE_NO, (uint16_t)(sor2_r16(TEXT_LINE_NO) + 1u));
    } else if ((int16_t)sor2_r16(SCROLL_B) >= (int16_t)r->height) {
        sor2_w16(SCROLL_B, (uint16_t)(sor2_r16(SCROLL_B) - r->height));
        const uint16_t line = sor2_r16(TEXT_LINE_NO);
        if (line == 0u) return;
        sor2_w16(TEXT_TILES, TILES_DIM);
        sor2_story_put_line(0x16u, (uint16_t)(line - 1u));
    } else if ((int16_t)sor2_r16(SCROLL_C) >= (int16_t)r->height) {
        sor2_w16(SCROLL_C, (uint16_t)(sor2_r16(SCROLL_C) - r->height));
        sor2_w32(STORY_SRC, STORY_COLOURS);
        sor2_w16(STORY_COUNT, STORY_COLOUR_COUNT);
        sor2_w16(FADE_OUT_FRAMES, LINES_FADE_FRAMES);
        sor2_w16(FADE_OUT_LEVEL, LINES_FADE_LEVEL);
        const uint16_t line = (uint16_t)(sor2_r16(TEXT_LINE_NO) - r->back);
        if ((int16_t)line < 6) return;
        sor2_w16(TEXT_TILES, TILES_NEW);
        sor2_story_put_line(r->third_row, line);
    }
}

/*
 * @routine $023948
 *
 * Step 0's Japanese set-up: the kanji font ($02F950) unpacked to $FF0000
 * ($0030C0) and sent by DMA ($0BC0 words to VRAM $0100, with the Z80 off
 * the bus, the first word again by the CPU), the font $02FF80 unpacked to
 * $FF0000, the text's map and slots cleared ($02449A), the Japanese line
 * table ($024682), two bytes a character and tile base 0. Interrupt
 * masking is left out.
 */
static void japanese_setup(void) {
    (void)sor2_decompress(KANJI_STREAM, STORY_BUFFER);
    sor2_dma_with_bus(0x940B93C0u, 0x96809500u, 0x977Fu, 0x4100u, 0x0080u, 0x41000000u, sor2_r16(STORY_BUFFER));
    (void)sor2_decompress(KANA_STREAM, STORY_BUFFER);
    sor2_story_text_clear();
    sor2_w32(TEXT_TABLE, JAPANESE_TEXT);
    sor2_w8(TEXT_CHAR_SIZE, 2u);
    sor2_w16(TILE_BASE, 0u);
}

/*
 * @routine $02391E
 *
 * One frame of the intro's story text (called while $FF9110 is set):
 * $FF9014 counts the frames and $FF9012 picks the step (the table at
 * $023934). Step 0 sets the text up: on an export console the export
 * line table ($02496E), one byte a character and the font ($001C40, tile
 * base $0760), on a Japanese console its own set-up ($023948); then the story's colours ($023A2E), the next step, the text's
 * scroll ($023A62), the story's palette ($02453E) and $FF9104, $FF9106,
 * $FF9014 cleared. Step 1 types the first line on row $18 ($15 on a
 * Japanese console; $023F70) until line 1 is reached, then holds with
 * $FF9036 0. Step 2, after $3C frames, types lines 1-3 on rows 4, 7 and
 * 10, a line's end ($FF9036 negative) cleared to 0 for the next; at its
 * end (line 4) the page ($023BA2). Step 3 ($023C46) types lines 4 and 5
 * and its page; step 4 ($023D50) rolls the text up. Its caller
 * ($022F84) reads no register.
 */
void sor2_story_text_frame(void) {
    sor2_w16(TEXT_FRAMES, (uint16_t)(sor2_r16(TEXT_FRAMES) + 1u));
    switch (sor2_r16(TEXT_STEP)) {
    case 0u:
        if (export_console()) {
            sor2_w32(TEXT_TABLE, EXPORT_TEXT);
            sor2_w8(TEXT_CHAR_SIZE, 1u);
            sor2_load_font();
            sor2_w16(TILE_BASE, EXPORT_TILE_BASE);
        } else {
            japanese_setup();
        }
        sor2_story_colours();
        sor2_w16(TEXT_STEP, (uint16_t)(sor2_r16(TEXT_STEP) + 1u));
        sor2_story_text_reset();
        sor2_story_palette();
        sor2_w16(FADE_IN_FRAMES, 0u);
        sor2_w16(FADE_OUT_FRAMES, 0u);
        sor2_w16(TEXT_FRAMES, 0u);
        return;
    case 1u:
        if (sor2_r16(TEXT_LINE_NO) == 1u) {
            sor2_w16(TEXT_CHAR, 0u);
            return;
        }
        sor2_story_type_text(export_console() ? FIRST_ROW_EXPORT : FIRST_ROW_JAPANESE);
        return;
    case 2u:
        if ((int16_t)sor2_r16(TEXT_FRAMES) < (int16_t)TEXT_WAIT) return;
        if (sor2_r16(TEXT_LINE_NO) == TEXT_END_LINE) {
            text_step2_page();
            return;
        }
        sor2_story_type_text((uint16_t)((uint16_t)(sor2_r16(TEXT_LINE_NO) - 1u) * 3u + 4u));
        if ((int16_t)sor2_r16(TEXT_CHAR) < 0) sor2_w16(TEXT_CHAR, 0u);
        return;
    case 3u:
        text_step3();
        return;
    case 4u:
        text_step4();
        return;
    default:
        sor2_outside_slice(0x023932u); /* a jump through the words after the table */
        return;
    }
}
