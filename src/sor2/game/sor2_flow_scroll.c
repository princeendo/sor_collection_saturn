/*
 * The background plane's scroll for the stage's section (M2.2b): the
 * dispatcher $003162 and the Stage 1 handlers it jumps to, with their
 * shared tail $0037FC, which draws the column or row of the background
 * that comes into view.
 */
#include "sor2_game.h"

enum {
    HANDLERS = 0x003178u,      /* per stage, then per section: word offsets to the handlers */
    TAIL_LISTS = 0x003DF6u,    /* per stage: a word offset to its background map list */
    STAGE = 0xFFFFFC42u,       /* word: the stage, a word offset */
    SECTION = 0xFFFFFC44u,     /* word: the section, a word offset */
    BACK_X = 0xFFFFFC1Au,      /* word: the background's X scroll */
    BACK_Y = 0xFFFFFC1Eu,      /* word: the background's Y scroll */
    CAMERA_X = 0xFFFFFC22u,    /* word */
    CAMERA_Y = 0xFFFFFC26u,    /* word */
    DRAW_X = 0xFFFFFC46u,      /* word: the X the drawing uses */
    DRAW_Y = 0xFFFFFC48u,      /* word: the Y the drawing uses */
    BACK_COMMAND = 0xFFFFFC78u, /* long: VDP write command of the background plane's first cell */
    LAST_COLUMN = 0xFFFFFC80u, /* word: the background X last drawn */
    LAST_ROW = 0xFFFFFC82u,    /* word: the background Y last drawn */
    ROW_BELOW = 0xF0u,         /* D4.W: the row $F0 pixels down */
    PHASE = 0xFFFFFC72u,       /* word: a sway or wave phase */
    SWAY_STEPS = 0x0032AEu,    /* eight words: $FC64 by the phase */
    WAVE_TABLE = 0x002198u,    /* words: a wave's line offsets, by the phase */
    LINE_TABLE_END = 0xFFFFEBB0u, /* the line scroll table, written downwards from here */
};

static inline uint32_t sx16(uint16_t v) { return (uint32_t)(int32_t)(int16_t)v; }

/* `at` + the signed word there (ADDA.W (A0),A0). */
static uint32_t follow(uint32_t at) { return at + sx16(sor2_be16(sor2_data(at, 2u))); }

/*
 * The tail at $0037FC (the handlers $003218 and $00323A branch to it):
 * with the stage's background map list ($003DF6 + $FC42 + the word
 * there),
 *  - when the background X $FC1A is not the last column drawn ($FC80):
 *    it becomes it, $FC46/$FC48 = X/Y and $003BE0 draws a column with
 *    the command at $FC78;
 *  - when the background Y $FC1E is not the last row drawn ($FC82): the
 *    row is $F0 pixels down (0 when Y is below the last, unsigned), Y
 *    becomes the last, $FC48/$FC46 = Y/X and $003CCA draws it.
 * Returns the registers the drawing leaves (`in` when it draws nothing).
 * The later stages' handlers (sor2_bg_scrolls.c) end in it too.
 */
sor2_left_t sor2_scroll_draw_tail(sor2_left_t in) {
    const uint32_t maps = follow(TAIL_LISTS + sx16(sor2_r16(STAGE)));
    const uint16_t x = sor2_r16(BACK_X);
    if (x != sor2_r16(LAST_COLUMN)) {
        sor2_w16(LAST_COLUMN, x);
        sor2_w16(DRAW_X, x);
        sor2_w16(DRAW_Y, sor2_r16(BACK_Y));
        in = sor2_draw_column(maps, sor2_r32(BACK_COMMAND), in);
    }
    const uint16_t y = sor2_r16(BACK_Y);
    const uint16_t last = sor2_r16(LAST_ROW);
    if (y == last) return in;
    sor2_w16(LAST_ROW, y);
    sor2_w16(DRAW_Y, y);
    sor2_w16(DRAW_X, sor2_r16(BACK_X));
    return sor2_draw_row(maps, y < last ? 0u : ROW_BELOW, sor2_r32(BACK_COMMAND), in);
}

/*
 * The handler $003288 (stage 2 area 8): while the phase $FC72 is 0 it is
 * set to $40 when $FC11's low seven bits are 0; otherwise it counts down
 * and $FC64 = the word at $0032AE + its bits 1-3.
 */
static void sway_phase(void) {
    const uint16_t phase = sor2_r16(PHASE);
    if (phase == 0u) {
        if ((sor2_r8(0xFFFFFC11u) & 0x7Fu) == 0u) sor2_w16(PHASE, 0x40u);
        return;
    }
    sor2_w16(PHASE, (uint16_t)(phase - 1u));
    const uint16_t i = (uint16_t)(sor2_r16(PHASE) & 0x0Eu);
    sor2_w16(0xFFFFFC64u, sor2_be16(sor2_data(SWAY_STEPS + i, 2u)));
}

/*
 * The handler $0032D6 (stage 2 areas $0A and $0C): background Y = camera
 * Y; with X the camera's and H = X >> 1 (arithmetic), the line scroll
 * table below $FFEBB0 (written downwards): 80 line pairs (H plus the
 * word at $002198 + the phase, then X; the phase is $FC72 with its low
 * byte stepping by 2), $FC73 up by 2, then 176 pairs (H, then X). It
 * leaves D3.W = H (returned as its low byte) and D2.W = the last wave
 * line's word.
 */
static sor2_left_t line_wave(sor2_left_t in) {
    sor2_w16(BACK_Y, sor2_r16(CAMERA_Y));
    const uint16_t x = sor2_r16(CAMERA_X);
    const uint16_t h = (uint16_t)((int16_t)x >> 1);
    uint32_t at = LINE_TABLE_END;
    uint16_t phase = sor2_r16(PHASE);
    uint16_t d2 = 0u;
    for (unsigned i = 0; i < 80u; i++) {
        at -= 2u;
        d2 = (uint16_t)(sor2_be16(sor2_data(WAVE_TABLE + sx16(phase), 2u)) + h);
        sor2_w16(at, d2);
        at -= 2u;
        sor2_w16(at, x);
        phase = (uint16_t)((phase & 0xFF00u) | (uint8_t)(phase + 2u));
    }
    sor2_w8(PHASE + 1u, (uint8_t)(sor2_r8(PHASE + 1u) + 2u));
    for (unsigned i = 0; i < 22u * 8u; i++) {
        at -= 2u;
        sor2_w16(at, h);
        at -= 2u;
        sor2_w16(at, x);
    }
    in.d3 = (uint8_t)h;
    in.d2 = (in.d2 & 0xFFFF0000u) | d2;
    return in;
}

/*
 * @routine $003162
 * @inside $003218 @inside $00322C @inside $00323A @inside $003276
 * @inside $003288 @inside $0032D6 (handlers of the $003176 table lifted as
 * this switch's cases)
 *
 * The background's scroll for the section: the handler at $003178 +
 * stage $FC42 (+ the word there) + section $FC44 (+ the word there).
 * The ones a Stage 1 route runs:
 *  - $003218 (sections 0, 2): background Y = camera Y, X = twice the
 *    camera X; then the tail $0037FC;
 *  - $00322C (sections 4, 6): background Y and X = the camera's;
 *  - $00323A (sections 8, $0A): Y = camera Y, X = camera X plus camera
 *    X >> 2 (arithmetic); then the tail;
 *  - $003252 (section $0C): sor2_layer_scroll_half.
 * The later stages' handlers are in sor2_bg_scrolls.c; $003616 (Stage 6,
 * sections 0 and 2) writes the D2.W its caller leaves (`in`'s). It
 * returns the D3.B, D6.W, D7.W, A6 and D2 the handler leaves (the tail's
 * drawing, $0032D6's D3; `in` otherwise), which the stage frame's area
 * flow reads; its other callers
 * ($005E1E, $008968, $00A566, and $008790, $0087A8, which jump here) read
 * none of them.
 */
sor2_left_t sor2_scroll_background(sor2_left_t in) {
    const uint32_t stage = follow(HANDLERS + sx16(sor2_r16(STAGE)));
    const uint32_t handler = follow(stage + sx16(sor2_r16(SECTION)));
    switch (handler) {
    case 0x003218u:
        sor2_w16(BACK_Y, sor2_r16(CAMERA_Y));
        sor2_w16(BACK_X, (uint16_t)(sor2_r16(CAMERA_X) * 2u));
        in = sor2_scroll_draw_tail(in);
        break;
    case 0x00322Cu:
        sor2_w16(BACK_Y, sor2_r16(CAMERA_Y));
        sor2_w16(BACK_X, sor2_r16(CAMERA_X));
        break;
    case 0x00323Au: {
        sor2_w16(BACK_Y, sor2_r16(CAMERA_Y));
        const uint16_t x = sor2_r16(CAMERA_X);
        sor2_w16(BACK_X, (uint16_t)(x + (uint16_t)((int16_t)x >> 2)));
        in = sor2_scroll_draw_tail(in);
        break;
    }
    case 0x003252u:
        sor2_layer_scroll_half();
        break;
    case 0x003276u:
        sor2_w16(BACK_Y, sor2_r16(CAMERA_Y));
        sor2_w16(BACK_X, (uint16_t)((int16_t)sor2_r16(CAMERA_X) >> 2));
        break;
    case 0x003288u:
        sway_phase();
        break;
    case 0x0032D6u:
        in = line_wave(in);
        break;
    case 0x003332u:
        sor2_bg_scroll_half_x();
        break;
    case 0x003344u:
        in = sor2_bg_scroll_camera_draw(in);
        break;
    case 0x003354u:
        in = sor2_bg_scroll_wave_columns(in);
        break;
    case 0x003448u:
        in = sor2_bg_scroll_line_wave_low(in);
        break;
    case 0x0034A4u:
        sor2_bg_scroll_eighth_x();
        break;
    case 0x0034B6u:
        in = sor2_bg_scroll_layers_draw(in);
        break;
    case 0x003510u:
        sor2_bg_scroll_fall_accel();
        break;
    case 0x00352Cu:
        sor2_bg_scroll_frame_shift_x();
        break;
    case 0x00354Eu:
        sor2_bg_scroll_sway_y();
        break;
    case 0x003596u:
        in = sor2_bg_scroll_sway_lines(in);
        break;
    case 0x003616u:
        in = sor2_bg_scroll_slide_lines_draw(in);
        break;
    case 0x0036C4u:
        in = sor2_bg_scroll_double_x_draw(in);
        break;
    case 0x0036D8u:
        sor2_bg_scroll_zero();
        break;
    case 0x0036E2u:
        in = sor2_bg_scroll_row_layers(in);
        break;
    case 0x003776u:
        in = sor2_bg_scroll_lower_to_mark(in);
        break;
    case 0x0037B6u:
        sor2_bg_scroll_hold();
        break;
    case 0x0037C0u:
        in = sor2_bg_scroll_step_to_mark(in);
        break;
    case 0x0037F2u:
        in = sor2_bg_scroll_camera_x_draw(in);
        break;
    default:
        sor2_outside_slice(handler);
        break;
    }
    return in;
}
