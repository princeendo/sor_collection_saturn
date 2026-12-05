/*
 * $0070EA sor2_draw_stat_bars: the character word in D0.W, the glyph
 * table in A2, the write command in D5. Its callers reload every register
 * they read; the port writes are compared.
 *
 * @from 1405
 * @every 1
 * @sweep FFFC22 0 0 --setreg D0 0
 * @sweep FFFC22 0 0 --setreg D0 2
 * @sweep FFFC22 0 0 --setreg D0 4
 * @sweep FFFC22 0 0 --setreg D0 6
 * @mutant s/(kind << 2)/(kind << 1)/
 * @mutant s/(\*sor2_data(rows + r, 1u) << 2)/(*sor2_data(rows + r, 1u) << 1)/
 * @mutant s/r < 5u/r < 4u/
 * @mutant s/i < 3u/i < 2u/
 * @mutant s/BAR_TILE_HIGH = 0x8700u/BAR_TILE_HIGH = 0x8600u/
 * @mutant s/BAR_ROW_STEP = 0x01000000u/BAR_ROW_STEP = 0x00800000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_draw_stat_bars((uint16_t)in->d[0], in->a[2], in->d[5]);
    return true;
}

SOR2_PARITY_ENTRY(0x0070EAu, call, "sor2_draw_stat_bars", 2u)
