/*
 * $008D76 sor1_ending_fade_start: no argument, no result.
 *
 * @mutant s/0x0404u/0x0405u/
 * @mutant s/^    next_step();/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_ending_fade_start();
    return true;
}

SOR1_PARITY_ENTRY(0x008D76u, call, "sor1_ending_fade_start", 0u)
