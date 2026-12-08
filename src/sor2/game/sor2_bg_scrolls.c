/*
 * The background scroll handlers of the later stages (M2.2c): the ones the
 * dispatcher $003162 (sor2_flow_scroll.c) jumps to from the table at
 * $003178 for Stages 3 to 8. Each sets the background's X and Y scroll
 * ($FFFC1A, $FFFC1E) from the camera's, and some write the line scroll
 * table (below $FFEBB0, or from $FFE7B0 up) or the column scroll table
 * ($FFEBB0 up, staged for VSRAM). Several end in the shared tail $0037FC
 * (sor2_scroll_draw_tail), which draws the column or row that comes into
 * view. The dispatcher's callers read D3.B, D6.W, D7.W and A6 afterwards;
 * a handler that changes D3 returns it, one that ends in the tail returns
 * what the tail leaves.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    BACK_X = 0xFFFFFC1Au,      /* word: the background's X scroll (+$FC1C: its fraction) */
    BACK_Y = 0xFFFFFC1Eu,      /* word: the background's Y scroll (+$FC20: its fraction) */
    CAMERA_X = 0xFFFFFC22u,    /* word */
    CAMERA_Y = 0xFFFFFC26u,    /* word */
    SECTION = 0xFFFFFC44u,     /* word: the section, a word offset */
    COLUMN_BASE = 0xFFFFFC4Eu, /* word: added to the camera Y in the column table */
    PHASE = 0xFFFFFC72u,       /* word: a wave phase or counter (+$FC73: its low byte) */
    SPEED = 0xFFFFFC74u,       /* long: a speed (word + fraction), or a work long */
    FRAME = 0xFFFFFC11u,       /* byte: the frame counter */
    LINES_UP = 0xFFFFE7B0u,    /* the line scroll table, written upwards from here */
    LINES_END = 0xFFFFEBB0u,   /* ... and its end, written downwards from here */
    COLUMNS_MID = 0xFFFFEBD8u, /* the column scroll table's middle */
    ROW_STEP = 0x20u,          /* one write in eight lines: a row of tiles */
    WAVE_LOW = 0x002098u,      /* words: a wave's line offsets, by the phase */
    WAVE_COLUMNS_X = 0xFE40u,  /* the camera X at which $003354 waves the columns */
    SHAKE_OFFSETS = 0x003546u, /* four words: 0, -$80, -$100, -$180 */
    LOWER_MARKS = 0x003764u,   /* words by the section: the Y $003776 lowers to */
    STEP_MARKS = 0x0037B6u,    /* words by the section: the Y $0037C0 steps to */
    SOUND_LOWERED = 0x044Bu,
    SOUND_STEPPED = 0x0449u,
};

static inline uint32_t sx16(uint16_t v) { return (uint32_t)(int32_t)(int16_t)v; }
static inline uint16_t asr16(uint16_t v, unsigned n) { return (uint16_t)((int16_t)v >> n); }

/* Background Y = camera Y (most handlers start so). */
static void back_y_camera(void) { sor2_w16(BACK_Y, sor2_r16(CAMERA_Y)); }

/*
 * @routine $003510
 *
 * Stage 4, sections $0A-$14: while the speed $FC74 (a long, word and
 * fraction) is not negative, the background Y long $FC1E grows by it, and
 * the speed by $100 (1/256 pixel) until its word is $11. No register its
 * callers read changes.
 */
void sor2_bg_scroll_fall_accel(void) {
    const uint32_t speed = sor2_r32(SPEED);
    if ((speed & 0x80000000u) != 0u) return;
    sor2_w32(BACK_Y, sor2_r32(BACK_Y) + speed);
    if (sor2_r16(SPEED) == 0x11u) return;
    sor2_w32(SPEED, sor2_r32(SPEED) + 0x100u);
}

/*
 * @routine $003332
 *
 * Stage 3, sections 0 and $0A: background Y = camera Y, X = camera X >> 1
 * (arithmetic). No register its callers read changes.
 */
void sor2_bg_scroll_half_x(void) {
    back_y_camera();
    sor2_w16(BACK_X, asr16(sor2_r16(CAMERA_X), 1u));
}

/*
 * @routine $003344
 *
 * Stage 3, sections 2-6: background Y and X = the camera's; then the tail
 * $0037FC. Returns what the tail leaves.
 */
sor2_left_t sor2_bg_scroll_camera_draw(sor2_left_t in) {
    back_y_camera();
    sor2_w16(BACK_X, sor2_r16(CAMERA_X));
    return sor2_scroll_draw_tail(in);
}

/*
 * @routine $003354
 *
 * Stage 3, section 8: background Y = camera Y. When camera X is not $FE40:
 * 256 line pairs from $FFE7B0 up (0, then camera X) and 20 column pairs
 * from $FFEBB0 up (0, then camera Y + $FC4E). At $FE40 the background
 * waves: with the phase P = $FC72 (word; negated, as a long, when $FC73
 * bit 1 is set) the long $FC74 starts at -(P << 7) and steps by P >> 2
 * (arithmetic), and each of the 256 line pairs is ($FC74's word, $FE40);
 * then with $FC74 = 0 and step 2P (P now the unnegated word), 10 times:
 * $FC74 += the step, W its word, the pair (camera Y + $FC4E, W, or -W
 * when bit 1 is clear) written down from $FFEBD8 and (-W when bit 1 is set,
 * else W; camera Y + $FC4E) up from it. Then the phase's high byte counts
 * by 2 up (bit 0 of $FC73 clear) or down (set): at the carry it turns, and
 * on the way down bit 1 flips. Returns D3.B (the last pair's up word; `in`
 * on the plain path) and D2.W (the last pair's down word; 0 on the plain
 * path).
 */
sor2_left_t sor2_bg_scroll_wave_columns(sor2_left_t in) {
    back_y_camera();
    if (sor2_r16(CAMERA_X) != WAVE_COLUMNS_X) {
        uint32_t at = LINES_UP;
        const uint16_t x = sor2_r16(CAMERA_X);
        for (unsigned i = 0; i < 256u; i++) {
            sor2_w16(at, 0u);
            sor2_w16(at + 2u, x);
            at += 4u;
        }
        at = LINES_END;
        const uint16_t y = (uint16_t)(sor2_r16(CAMERA_Y) + sor2_r16(COLUMN_BASE));
        for (unsigned i = 0; i < 20u; i++) {
            sor2_w16(at, 0u);
            sor2_w16(at + 2u, y);
            at += 4u;
        }
        in.d2 &= 0xFFFF0000u;
        return in;
    }
    const uint16_t x = sor2_r16(CAMERA_X);
    uint32_t step = sor2_r16(PHASE);
    if ((sor2_r8(PHASE + 1u) & 0x02u) != 0u) step = 0u - step;
    sor2_w32(SPEED, 0u - (step << 7));
    step = (uint32_t)((int32_t)step >> 2);
    uint32_t at = LINES_UP;
    for (unsigned i = 0; i < 256u; i++) {
        sor2_w16(at, sor2_r16(SPEED));
        sor2_w16(at + 2u, x);
        at += 4u;
        sor2_w32(SPEED, sor2_r32(SPEED) + step);
    }
    uint32_t down = COLUMNS_MID;
    uint32_t up = COLUMNS_MID;
    const uint16_t y = (uint16_t)(sor2_r16(CAMERA_Y) + sor2_r16(COLUMN_BASE));
    const uint32_t step2 = (uint32_t)sor2_r16(PHASE) * 2u;
    sor2_w32(SPEED, 0u);
    uint16_t d3 = 0u, d2 = 0u;
    for (unsigned i = 0; i < 10u; i++) {
        sor2_w32(SPEED, sor2_r32(SPEED) + step2);
        d2 = sor2_r16(SPEED);
        d3 = d2;
        if ((sor2_r8(PHASE + 1u) & 0x02u) != 0u) d3 = (uint16_t)(0u - d3);
        else d2 = (uint16_t)(0u - d2);
        down -= 2u;
        sor2_w16(down, y);
        down -= 2u;
        sor2_w16(down, d2);
        sor2_w16(up, d3);
        sor2_w16(up + 2u, y);
        up += 4u;
    }
    in.d3 = (uint8_t)d3;
    in.d2 = (in.d2 & 0xFFFF0000u) | d2;
    const uint16_t phase = sor2_r16(PHASE);
    if ((sor2_r8(PHASE + 1u) & 0x01u) == 0u) {
        sor2_w16(PHASE, (uint16_t)(phase + 0x200u));
        if (phase + 0x200u <= 0xFFFFu) return in;
        sor2_w8(PHASE + 1u, (uint8_t)(sor2_r8(PHASE + 1u) | 0x01u));
        sor2_w16(PHASE, (uint16_t)(sor2_r16(PHASE) - 0x200u));
        return in;
    }
    sor2_w16(PHASE, (uint16_t)(phase - 0x200u));
    if (phase >= 0x200u) return in;
    sor2_w8(PHASE + 1u, (uint8_t)(sor2_r8(PHASE + 1u) & ~0x01u));
    sor2_w8(PHASE + 1u, (uint8_t)(sor2_r8(PHASE + 1u) ^ 0x02u));
    sor2_w16(PHASE, (uint16_t)(sor2_r16(PHASE) + 0x200u));
    return in;
}

/*
 * @routine $003448
 *
 * Stage 3, sections $0C-$10: background Y = camera Y; with X the camera's
 * and H = X >> 1 (arithmetic), the line table below $FFEBB0 (written
 * downwards): 144 pairs (X, then H plus the word at $002098 + the phase,
 * whose low byte steps by 2), $FC73 up by 2, then 112 pairs (X, then H).
 * Returns D3.B = H's low byte and D2.W = the last wave line's word.
 */
sor2_left_t sor2_bg_scroll_line_wave_low(sor2_left_t in) {
    back_y_camera();
    const uint16_t x = sor2_r16(CAMERA_X);
    const uint16_t h = asr16(x, 1u);
    uint32_t at = LINES_END;
    uint16_t phase = sor2_r16(PHASE);
    uint16_t d2 = 0u;
    for (unsigned i = 0; i < 144u; i++) {
        at -= 2u;
        sor2_w16(at, x);
        at -= 2u;
        d2 = (uint16_t)(sor2_be16(sor2_data(WAVE_LOW + sx16(phase), 2u)) + h);
        sor2_w16(at, d2);
        phase = (uint16_t)((phase & 0xFF00u) | (uint8_t)(phase + 2u));
    }
    sor2_w8(PHASE + 1u, (uint8_t)(sor2_r8(PHASE + 1u) + 2u));
    for (unsigned i = 0; i < 14u * 8u; i++) {
        at -= 2u;
        sor2_w16(at, x);
        at -= 2u;
        sor2_w16(at, h);
    }
    in.d3 = (uint8_t)h;
    in.d2 = (in.d2 & 0xFFFF0000u) | d2;
    return in;
}

/*
 * @routine $0034A4
 *
 * Stage 4, sections 0 and 2: background Y = camera Y, X = camera X >> 3
 * (arithmetic). No register its callers read changes.
 */
void sor2_bg_scroll_eighth_x(void) {
    back_y_camera();
    sor2_w16(BACK_X, asr16(sor2_r16(CAMERA_X), 3u));
}

/*
 * @routine $0034B6
 *
 * Stage 4, sections 4-8: background Y = camera Y, X = camera X; with
 * H = X >> 1 and Q = H >> 1 (arithmetic), the first line of each row of
 * the line table from $FFE7B0 up: 17 rows (X, Q), one (X, H), one
 * (X, H + Q), 13 rows (X, X). Then the tail $0037FC, with D3.B = H + Q
 * and D2.W = H.
 */
sor2_left_t sor2_bg_scroll_layers_draw(sor2_left_t in) {
    back_y_camera();
    const uint16_t x = sor2_r16(CAMERA_X);
    sor2_w16(BACK_X, x);
    const uint16_t h = asr16(x, 1u);
    const uint16_t q = asr16(h, 1u);
    const uint16_t hq = (uint16_t)(h + q);
    uint32_t at = LINES_UP;
    for (unsigned i = 0; i < 17u; i++, at += ROW_STEP) {
        sor2_w16(at, x);
        sor2_w16(at + 2u, q);
    }
    sor2_w16(at, x);
    sor2_w16(at + 2u, h);
    at += ROW_STEP;
    sor2_w16(at, x);
    sor2_w16(at + 2u, hq);
    at += ROW_STEP;
    for (unsigned i = 0; i < 13u; i++, at += ROW_STEP) {
        sor2_w16(at, x);
        sor2_w16(at + 2u, x);
    }
    in.d3 = (uint8_t)hq;
    in.d2 = (in.d2 & 0xFFFF0000u) | h;
    return sor2_scroll_draw_tail(in);
}

/*
 * @routine $00352C
 *
 * Stage 4, section $16: background X = camera X plus the word at $003546 +
 * (frame $FC11 & $18) >> 2: 0, -$80, -$100 or -$180, eight frames each.
 * No register its callers read changes.
 */
void sor2_bg_scroll_frame_shift_x(void) {
    const uint32_t i = (uint32_t)((sor2_r8(FRAME) & 0x18u) >> 2);
    sor2_w16(BACK_X, (uint16_t)(sor2_be16(sor2_data(SHAKE_OFFSETS + i, 2u)) + sor2_r16(CAMERA_X)));
}

/*
 * @routine $00354E
 *
 * Stage 5, sections 0-4: background X = camera X, Y = the sway offset
 * ($00355E, sor2_stage_sway). No register its callers read changes.
 */
void sor2_bg_scroll_sway_y(void) {
    sor2_w16(BACK_X, sor2_r16(CAMERA_X));
    sor2_w16(BACK_Y, sor2_stage_sway());
}

/*
 * @routine $003596
 *
 * Stage 5, sections 6-$0A: the sway step ($00355E, its offset unused),
 * background Y = 0; the line table below $FFEBB0 (written downwards), with
 * X the camera's: 176 words X; 64 pairs (X, W), where the longs below
 * $FFA000 (from $FF9FFC down) each drop by $1xxxx (the low word starting
 * at 0 and dropping by $300 each) and W is the long's word; then 104 pairs
 * (X, 0). Returns D3.B: the step's low byte, 0 at the end, and D2.W = 0.
 */
sor2_left_t sor2_bg_scroll_sway_lines(sor2_left_t in) {
    (void)sor2_stage_sway();
    sor2_w16(BACK_Y, 0u);
    uint32_t at = LINES_END;
    const uint16_t x = sor2_r16(CAMERA_X);
    for (unsigned i = 0; i < 176u; i++) {
        at -= 2u;
        sor2_w16(at, x);
    }
    uint32_t layer = 0xFFFFA000u;
    uint32_t step = 0x00010000u;
    for (unsigned i = 0; i < 64u; i++) {
        layer -= 4u;
        sor2_w32(layer, sor2_r32(layer) - step);
        at -= 2u;
        sor2_w16(at, x);
        at -= 2u;
        sor2_w16(at, sor2_r16(layer));
        step = (step & 0xFFFF0000u) | (uint16_t)(step - 0x300u);
    }
    for (unsigned i = 0; i < 13u * 8u; i++) {
        at -= 2u;
        sor2_w16(at, x);
        at -= 2u;
        sor2_w16(at, 0u);
    }
    in.d3 = (uint8_t)step;
    in.d2 &= 0xFFFF0000u;
    return in;
}

/*
 * @routine $0036C4
 *
 * Stage 6, sections 4-8: background Y = camera Y, X = twice camera X; then
 * the tail $0037FC. Returns what the tail leaves.
 */
sor2_left_t sor2_bg_scroll_double_x_draw(sor2_left_t in) {
    back_y_camera();
    sor2_w16(BACK_X, (uint16_t)(sor2_r16(CAMERA_X) * 2u));
    return sor2_scroll_draw_tail(in);
}

/*
 * @routine $0036D8
 *
 * Stage 6, section $0A: background X and Y = 0. No register its callers
 * read changes.
 */
void sor2_bg_scroll_zero(void) {
    sor2_w16(BACK_Y, 0u);
    sor2_w16(BACK_X, 0u);
}

/*
 * @routine $0036E2
 *
 * Stage 7, sections 0-4: background Y = camera Y; with X the camera's,
 * H = X >> 1, Q = H >> 1 (arithmetic) and P the counter $FC72, the first
 * line of each row of the line table from $FFE7B0 up: 8 rows (Q, X), 2
 * (H, X), one (X - (P >> 1), X), one (H, X), 4 (X - P, X), 16 (H, X).
 * P goes up by 1. Returns D3.B = X - P's low byte and D2.W = H.
 */
sor2_left_t sor2_bg_scroll_row_layers(sor2_left_t in) {
    back_y_camera();
    const uint16_t x = sor2_r16(CAMERA_X);
    const uint16_t h = asr16(x, 1u);
    const uint16_t q = asr16(h, 1u);
    uint32_t at = LINES_UP;
    for (unsigned i = 0; i < 8u; i++, at += ROW_STEP) {
        sor2_w16(at, q);
        sor2_w16(at + 2u, x);
    }
    for (unsigned i = 0; i < 2u; i++, at += ROW_STEP) {
        sor2_w16(at, h);
        sor2_w16(at + 2u, x);
    }
    sor2_w16(at, (uint16_t)(x - asr16(sor2_r16(PHASE), 1u)));
    sor2_w16(at + 2u, x);
    at += ROW_STEP;
    sor2_w16(at, h);
    sor2_w16(at + 2u, x);
    at += ROW_STEP;
    const uint16_t near = (uint16_t)(x - sor2_r16(PHASE));
    for (unsigned i = 0; i < 4u; i++, at += ROW_STEP) {
        sor2_w16(at, near);
        sor2_w16(at + 2u, x);
    }
    for (unsigned i = 0; i < 16u; i++, at += ROW_STEP) {
        sor2_w16(at, h);
        sor2_w16(at + 2u, x);
    }
    sor2_w16(PHASE, (uint16_t)(sor2_r16(PHASE) + 1u));
    in.d3 = (uint8_t)near;
    in.d2 = (in.d2 & 0xFFFF0000u) | h;
    return in;
}

/*
 * @routine $003776
 *
 * Stage 7, sections 6-$10: the background is
 * lowered to the mark M, the word at $003764 + the section. At M it
 * returns at once (`in`). Otherwise X long $FC1A drops by half a pixel
 * ($8000) unless X is $FE40, and Y long $FC1E too; on reaching M, sound
 * $044B. Then the tail $0037FC; returns what it leaves.
 */
sor2_left_t sor2_bg_scroll_lower_to_mark(sor2_left_t in) {
    const uint16_t mark = sor2_be16(sor2_data(LOWER_MARKS + sx16(sor2_r16(SECTION)), 2u));
    if (mark == sor2_r16(BACK_Y)) return in;
    if (sor2_r16(BACK_X) != WAVE_COLUMNS_X) sor2_w32(BACK_X, sor2_r32(BACK_X) - 0x8000u);
    sor2_w32(BACK_Y, sor2_r32(BACK_Y) - 0x8000u);
    if (mark == sor2_r16(BACK_Y)) sor2_sound_request(SOUND_LOWERED);
    return sor2_scroll_draw_tail(in);
}

/*
 * @routine $0037B6
 *
 * Stage 7, section $12, and Stage 8, section 0: nothing (an RTS).
 */
void sor2_bg_scroll_hold(void) {}

/*
 * @routine $0037C0
 *
 * Stage 8, sections 2-8: background X = camera X; the background Y moves
 * up a pixel a frame to the mark M, the word at $0037B6 + the section. At
 * M it returns at once (`in`); on reaching it, sound $0449. Then the tail
 * $0037FC; returns what it leaves.
 */
sor2_left_t sor2_bg_scroll_step_to_mark(sor2_left_t in) {
    sor2_w16(BACK_X, sor2_r16(CAMERA_X));
    const uint16_t mark = sor2_be16(sor2_data(STEP_MARKS + sx16(sor2_r16(SECTION)), 2u));
    if (mark == sor2_r16(BACK_Y)) return in;
    sor2_w16(BACK_Y, (uint16_t)(sor2_r16(BACK_Y) - 1u));
    if (mark == sor2_r16(BACK_Y)) sor2_sound_request(SOUND_STEPPED);
    return sor2_scroll_draw_tail(in);
}

/*
 * @routine $0037F2
 *
 * Stage 8, section $0A: background X = camera X; then the tail $0037FC.
 * Returns what the tail leaves.
 */
sor2_left_t sor2_bg_scroll_camera_x_draw(sor2_left_t in) {
    sor2_w16(BACK_X, sor2_r16(CAMERA_X));
    return sor2_scroll_draw_tail(in);
}

/*
 * @routine $003616
 *
 * Stage 6, sections 0 and 2: background Y = camera Y; with X the camera's
 * ($FC22), when X equals $FC74 the slide is stopped (D3 = D6 = 0, else
 * D3 = $10000, D6 = $200); $FC74 = X; the line table down from $FFEBB0:
 * 96 pairs (X, D2.W), then for 96 rows the long at $FFA000 - 4 * (row
 * + 1) less D3 (D3 less D6 each row), and the pair (X, the wave word at
 * $002198 + P + the long's high word), P the phase $FC72 with its low
 * byte stepping by 2; $FC73 += 2; then 64 pairs (X, X >> 1), and
 * background X = X >> 1 (arithmetic); then the tail $0037FC.
 * The D2.W written is `in`'s: the one $003162's caller leaves, from
 * $00385C ($FC44 << 2 when it draws no column, 0 or $FFFF after $003BE0,
 * $FFFF when $FC48 & $F8 is not 0), or, when both players' +$82 are
 * negative, what came before (the item pass $010AF0's handlers,
 * SOR2_LOOSE_D2). Returns what the tail leaves, with D3.B (0), D6.W and
 * D2.W (X >> 1) set as the tail gets them.
 */
sor2_left_t sor2_bg_scroll_slide_lines_draw(sor2_left_t in) {
    const uint16_t d2 = (uint16_t)in.d2;
    back_y_camera();
    uint32_t d3 = 0x10000u, d6 = 0x200u;
    const uint16_t x = sor2_r16(CAMERA_X);
    if (x == sor2_r16(SPEED)) {
        d3 = 0u;
        d6 = 0u;
    }
    sor2_w16(SPEED, x);
    uint32_t at = LINES_END;
    for (unsigned i = 0; i < 96u; i++) {
        at -= 2u;
        sor2_w16(at, x);
        at -= 2u;
        sor2_w16(at, d2);
    }
    uint32_t a1 = 0xFFFFA000u;
    uint16_t p = sor2_r16(PHASE);
    for (unsigned i = 0; i < 96u; i++) {
        a1 -= 4u;
        sor2_w32(a1, sor2_r32(a1) - d3);
        const uint16_t v = (uint16_t)(sor2_be16(sor2_data(0x002198u + sx16(p), 2u)) + sor2_r16(a1));
        at -= 2u;
        sor2_w16(at, x);
        at -= 2u;
        sor2_w16(at, v);
        d3 -= d6;
        p = (uint16_t)((p & 0xFF00u) | (uint8_t)(p + 2u));
    }
    sor2_w8(PHASE + 1u, (uint8_t)(sor2_r8(PHASE + 1u) + 2u));
    const uint16_t h = asr16(x, 1u);
    for (unsigned i = 0; i < 64u; i++) {
        at -= 2u;
        sor2_w16(at, x);
        at -= 2u;
        sor2_w16(at, h);
    }
    sor2_w16(BACK_X, h);
    in.d3 = (uint8_t)d3;
    in.d6 = (uint16_t)d6;
    in.d2 = (in.d2 & 0xFFFF0000u) | h;
    return sor2_scroll_draw_tail(in);
}
