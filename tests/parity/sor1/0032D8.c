/*
 * $0032D8 sor1_state_7d: the object A0. No result.
 *
 * @mutant s/0x0032F2u/0x0032F3u/
 * @mutant s/v < 0x80u ? v : 0u/v/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_7d(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0032D8u, call, "sor1_state_7d", 0u)
