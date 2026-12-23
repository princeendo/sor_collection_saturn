/*
 * $008D6A sor1_ending_b930: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFB930 00 --set8 FFF910 00 --set8 FFF911 10
 * @mutant s/0xFFB930u, 2u/0xFFB930u, 1u/
 * @mutant s/^    next_step();//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_ending_b930();
    return true;
}

SOR1_PARITY_ENTRY(0x008D6Au, call, "sor1_ending_b930", 0u)
