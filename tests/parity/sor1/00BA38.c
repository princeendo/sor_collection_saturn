/*
 * $00BA38 sor1_scroll_a_add: the amount D0, the lines D1. No result.
 *
 * @sweep FFFF00 0 0  --setreg D0 FFF0 --setreg D1 30002
 * @mutant s/0xFF5E00u + (lines/0xFF5E02u + (lines/
 * @mutant s/(lines >> 16) + 1u/(lines >> 16) + 2u/
 * @mutant s/(lines \& 0xFFFFu) \* 4u/(lines \& 0xFFFFu) * 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_scroll_a_add((uint16_t)in->d[0], in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x00BA38u, call, "sor1_scroll_a_add", 0u)
