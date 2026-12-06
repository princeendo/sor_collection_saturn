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
    FIRST_ROW_EXPORT = 0x18u,     /* the first line's text row */
    FIRST_ROW_JAPANESE = 0x15u,
    TEXT_WAIT = 0x3Cu,            /* frames before the later lines */
    TEXT_END_LINE = 4u,           /* step 2 types lines 1-3 */
};

/*
 * @routine $02391E
 *
 * One frame of the intro's story text (called while $FF9110 is set):
 * $FF9014 counts the frames and $FF9012 picks the step (the table at
 * $023934). Step 0 sets the text up: on an export console the export
 * line table ($02496E), one byte a character and the font ($001C40, tile
 * base $0760; the Japanese set-up, with its kanji font, is outside the
 * slice); then the story's colours ($023A2E), the next step, the text's
 * scroll ($023A62), the story's palette ($02453E) and $FF9104, $FF9106,
 * $FF9014 cleared. Step 1 types the first line on row $18 ($15 on a
 * Japanese console; $023F70) until line 1 is reached, then holds with
 * $FF9036 0. Step 2, after $3C frames, types lines 1-3 on rows 4, 7 and
 * 10, a line's end ($FF9036 negative) cleared to 0 for the next. Its end
 * (line 4) and steps 3 and 4 are outside the slice. Its caller ($022F84)
 * reads no register.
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
            sor2_outside_slice(0x023948u);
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
            sor2_outside_slice(0x023BA2u);
            return;
        }
        sor2_story_type_text((uint16_t)((uint16_t)(sor2_r16(TEXT_LINE_NO) - 1u) * 3u + 4u));
        if ((int16_t)sor2_r16(TEXT_CHAR) < 0) sor2_w16(TEXT_CHAR, 0u);
        return;
    case 3u:
        sor2_outside_slice(0x023C46u);
        return;
    case 4u:
        sor2_outside_slice(0x023D50u);
        return;
    default:
        sor2_outside_slice(0x023932u); /* a jump through the words after the table */
        return;
    }
}
