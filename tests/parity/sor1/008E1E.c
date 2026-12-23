/*
 * $008E1E sor1_ending_fade_out: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB0C 00 --set8 FFFB0D 01 --set8 FFFF00 00 --set8 FFFF01 10
 * @sweep FFFF00 0 0 --set8 FFFB0C 00 --set8 FFFB0D 02 --set8 FFFF00 00 --set8 FFFF01 10
 * @mutant s/fade_out() == 0u/fade_out() != 0u/
 * @mutant s/0xFFFF00u, 0u/0xFFFF00u, 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_ending_fade_out();
    return true;
}

SOR1_PARITY_ENTRY(0x008E1Eu, call, "sor1_ending_fade_out", 0u)
