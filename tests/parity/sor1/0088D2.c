/*
 * $0088D2 sor1_fade_in_next: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB0C 00 --set8 FFFB0D 01
 * @sweep FFFF00 0 0 --set8 FFFB0C 00 --set8 FFFB0D 02
 * @sweep FFFF00 0 0 --set8 FFFB0C 00 --set8 FFFB0D 00
 * @mutant s/sor1_fade_in_all() == 0u/sor1_fade_in_all() != 0u/
 * @mutant s/0xFFF910u) + 2u/0xFFF910u) + 4u/
 * @mutant s/if (sor1_fade_in_all() == 0u)/(void)sor1_fade_in_all();/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_fade_in_next();
    return true;
}

SOR1_PARITY_ENTRY(0x0088D2u, call, "sor1_fade_in_next", 0u)
