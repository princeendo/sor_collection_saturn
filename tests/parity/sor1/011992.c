/*
 * $011992 sor1_options_reset: no argument, no result.
 *
 * @mutant s/0xFFFFCAu, 1u/0xFFFFCAu, 0u/
 * @mutant s/0xFFFFC6u, 1u/0xFFFFC6u, 2u/
 * @mutant s/    sor1_options_default();/    ;/
 * @sweep FFFF00 0 0 --set8 FFFF1A 00 --set8 FFFF1B 00 --set8 FFFF1C 00 --set8 FFFF1D 00 --set8 FFFFC6 00 --set8 FFFFC7 00 --set8 FFFFCA 00 --set8 FFFFCB 00
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_options_reset();
    return true;
}

SOR1_PARITY_ENTRY(0x011992u, call, "sor1_options_reset", 0u)
