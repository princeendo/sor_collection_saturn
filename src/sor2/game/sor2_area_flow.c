/*
 * The dispatcher at a stage area's end ($008188). It runs once a frame,
 * so it is not in sor2_flow_area.c, which is compiled for size.
 */
#include "sor2_game.h"

enum {
    STAGE = 0xFFFFFC42u,        /* word: the stage, a word offset */
    AREA = 0xFFFFFC44u,         /* word: the area, a word offset */
    SCRIPT_TIMER = 0xFFFFFA40u, /* word: the stage script's timer */
    SCRIPT_FLAGS = 0xFFFFFA5Eu, /* byte: bit 4, the timer's warning sounded */
    AREA_DONE = 0xFFFFFC4Au,    /* byte: nonzero at an area's end */
    TIMER = 0xFFFFFC3Cu,        /* word: the stage timer, BCD */
    TIMER_FRAMES = 0xFFFFFC3Eu, /* byte */
};

static inline uint32_t sx16(uint16_t v) { return (uint32_t)(int32_t)(int16_t)v; }
static uint32_t follow(uint32_t at) { return at + sx16(sor2_be16(sor2_data(at, 2u))); }
/* table + stage (+ the signed word there), + area (+ the signed word there) */
static uint32_t by_area(uint32_t table) {
    const uint32_t stage = follow(table + sx16(sor2_r16(STAGE)));
    return follow(stage + sx16(sor2_r16(AREA)));
}

/*
 * @routine $008188
 *
 * The stage script's timer and the area's end, once a frame. While the
 * timer $FFFA40 runs it counts down; at counts with bit 3 or 4 set, bit 4
 * of $FFFA5E is set and, the first time, the sound $0439 requested (the
 * original jumps to the driver, D1 = 0). Otherwise bit 4 of $FFFA5E is
 * cleared and, at an area's end ($FFFC4A set): the area's end handler
 * from $0081B2 (stage 0: $00839C, $008506, $008452, $00897E; later
 * stages also $00839E, $00845C, $008510, $008976, $00841A, $008550,
 * $008626) with the caller's D6.W, D7.W and A6 (`d6`, `d7`,
 * `a6`) and D3.B (`d3`); the timer $FFFC3C = $9900 and $FFFC3E cleared,
 * drawn ($001CA6); $FFFC4A cleared; the next area (+2), or the next
 * stage's first, and its set-up ($00910C, which the original jumps to).
 * After the last stage ($10) the game's end at $008234 (sor2_game_end,
 * with `d3`). `d2` is the caller's D2: the set-up gets it as the end
 * handler leaves it (the fades' and walk-off's frame waits, the letters
 * of the stage clear: sor2_end_fade, sor2_area_walk_off,
 * sor2_stage_clear); $001CA6 writes no D2 long. The other end handlers
 * lead to set-ups that read no D2, and pass `d2` on. Its callers
 * ($0076AC, $005E26) read no register it leaves.
 */
void sor2_area_flow(uint8_t d3, uint16_t d6, uint16_t d7, uint32_t a6, uint32_t d2) {
    if (sor2_r16(SCRIPT_TIMER) != 0u) {
        const uint16_t t = (uint16_t)(sor2_r16(SCRIPT_TIMER) - 1u);
        sor2_w16(SCRIPT_TIMER, t);
        if ((t & 0x18u) != 0u) {
            const uint8_t f = sor2_r8(SCRIPT_FLAGS);
            sor2_w8(SCRIPT_FLAGS, (uint8_t)(f | 0x10u));
            if ((f & 0x10u) == 0u) sor2_sound_request(0x0439u);
            return;
        }
    }
    sor2_w8(SCRIPT_FLAGS, (uint8_t)(sor2_r8(SCRIPT_FLAGS) & ~0x10u));
    if (sor2_r8(AREA_DONE) == 0u) return;
    const uint32_t handler = by_area(0x0081B2u);
    switch (handler) {
    case 0x00839Cu: sor2_area_end_none(); break;
    case 0x008506u: d2 = sor2_end_fade_sound(d6, d7, a6, d2); break;
    case 0x008452u: d2 = sor2_area_walk_off_sound(d3, d2); break;
    case 0x00897Eu: d2 = sor2_stage_clear(); break;
    case 0x008976u: d2 = sor2_stage_clear_last(); break;
    case 0x00839Eu: sor2_area_end_heal(); break;
    case 0x00845Cu: d2 = sor2_area_walk_off(d3, d2); break;
    case 0x008510u: d2 = sor2_end_fade(d6, d7, a6, d2); break;
    case 0x00841Au: sor2_area_end_glide(d3); break;
    case 0x008550u: sor2_area_end_line_up(d3); break;
    case 0x008626u: sor2_area_end_walk_out(d3); break;
    default: sor2_outside_slice(handler); break;
    }
    sor2_w16(TIMER, 0x9900u);
    sor2_w8(TIMER_FRAMES, 0u);
    sor2_draw_timer();
    sor2_w8(AREA_DONE, 0u);
    sor2_w16(AREA, (uint16_t)(sor2_r16(AREA) + 2u));
    const uint16_t areas = sor2_be16(sor2_data(0x0081C6u + sx16(sor2_r16(STAGE)), 2u));
    if (sor2_r16(AREA) != areas) {
        sor2_area_setup(d3, d2);
        return;
    }
    sor2_w16(AREA, 0u);
    sor2_w16(STAGE, (uint16_t)(sor2_r16(STAGE) + 2u));
    if (sor2_r16(STAGE) != 0x10u) {
        sor2_area_setup(d3, d2);
        return;
    }
    sor2_game_end(d3);
}
