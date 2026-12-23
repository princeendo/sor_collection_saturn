/*
 * $01046C sor1_copy80: from A1 to A2. No result.
 *
 * @mutant s/i < 80u/i < 64u/
 * @mutant s/from + i, to + i/from, to + i/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_copy80(in->a[1], in->a[2]);
    return true;
}

SOR1_PARITY_ENTRY(0x01046Cu, call, "sor1_copy80", 0u)
