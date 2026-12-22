/*
 * $010484 sor1_copy32: from A1 to A2. The addresses after are not compared.
 *
 * @mutant s/from + 16u, to + 16u/from + 16u, to/
 * @mutant s/from + 16u, to + 16u/from, to + 16u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_copy32(in->a[1], in->a[2]);
    return true;
}

SOR1_PARITY_ENTRY(0x010484u, call, "sor1_copy32", 0u)
