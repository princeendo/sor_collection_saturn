/*
 * $008F98 sor1_palette_slide: $008F5A reads D0.W's zero flag.
 *
 * @sweep FFFB00 0 3
 * @mutant s/\& 3u) == 0u/\& 1u) == 0u/
 * @mutant s/0xFFFB02u) - 2u/0xFFFB02u) - 4u/
 * @mutant s/i < 22u/i < 20u/
 * @mutant s/    return place;/    return place + 1u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    return sor1_palette_slide() == (uint16_t)ref->end.d[0];
}

SOR1_PARITY_ENTRY(0x008F98u, call, "sor1_palette_slide", 0u)
