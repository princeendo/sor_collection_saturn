/*
 * $00352C sor2_bg_scroll_frame_shift_x: Stage 4, section $16, through
 * $003162's jump; no register its callers read changes. Work RAM is
 * compared.
 *
 * @from 60150
 * @every 5
 * @mutant s/\& 0x18u) >> 2)/\& 0x18u) >> 3)/
 * @mutant s/SHAKE_OFFSETS = 0x003546u/SHAKE_OFFSETS = 0x003548u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_bg_scroll_frame_shift_x();
    return true;
}

SOR2_PARITY_ENTRY(0x00352Cu, call, "sor2_bg_scroll_frame_shift_x", 0u)
