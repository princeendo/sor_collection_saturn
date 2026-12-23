/*
 * $008D74 sor1_ending_hold: no argument, no result.
 *
 * @mutant s/ending_hold(void) { }/ending_hold(void) { next_step(); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_ending_hold();
    return true;
}

SOR1_PARITY_ENTRY(0x008D74u, call, "sor1_ending_hold", 0u)
