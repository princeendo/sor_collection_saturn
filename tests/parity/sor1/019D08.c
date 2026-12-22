/*
 * $019D08 sor1_sea_start: no argument, no result.
 *
 * @mutant s/0xFFFA55u, 4u/0xFFFA55u, 5u/
 * @mutant s/0x0238u/0x0239u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_sea_start();
    return true;
}

SOR1_PARITY_ENTRY(0x019D08u, call, "sor1_sea_start", 0u)
