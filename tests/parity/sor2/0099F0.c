/*
 * $0099F0 sor2_script_area_palette: the dispatcher $009382's A6, D6, D5
 * and D7. Work RAM is compared.
 *
 * @every 1
 * @sweep FFFC22 0 0 --setreg D5 3
 * @mutant s/sor2_w16(SCRIPT_TIMER, 0x00E0u);/sor2_w16(SCRIPT_TIMER, 0x00E1u);/
 * @mutant s/sor2_fade_palette(src, offset, level, count);/sor2_fade_palette(src, offset, level, 0x0Fu);/
 * @mutant s/sor2_fade_palette(src, offset, level, count);/sor2_fade_palette(src, offset, 0u, count);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_script_area_palette(in->a[6], (uint16_t)in->d[6], (uint16_t)in->d[5], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x0099F0u, call, "sor2_script_area_palette", 0u)
