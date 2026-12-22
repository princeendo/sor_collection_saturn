/*
 * $003614 sor1_state_speed: the object A0. No result.
 *
 * @sweep FFB858 0 0 --set8 FFB858 04 --set8 FFB8D8 04
 * @sweep FFB850 0 0 --set8 FFB850 01 --set8 FFB8D0 01
 * @mutant s/0u - x : x/x : 0u - x/
 * @mutant s/flags \& 4u) == 0u/flags \& 8u) == 0u/
 * @mutant s/\& 0xFBu/\& 0xFFu/
 * @mutant s/0xFEu) + 1u/0xFEu)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_speed(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x003614u, call, "sor1_state_speed", 0u)
