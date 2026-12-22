/*
 * $010514 sor1_frame_wait_short: both sides are compared at the poll.
 *
 * @mutant s/sor1_w8(0xFFFA00u, 2u)/sor1_w8(0xFFFA00u, 3u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor1_frame_wait_short();
    return true;
}

SOR1_PARITY_ENTRY(0x010514u, call, "sor1_frame_wait_short", 0u)
