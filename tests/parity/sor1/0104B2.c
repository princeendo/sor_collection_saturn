/*
 * $0104B2 sor1_cells_send72: the bytes A1 (A2 is the data port). No result.
 *
 * @sweep FFFF00 0 0 --setreg A1 1A68E
 * @mutant s/sor1_be32(cells)/sor1_be32(cells + 4)/
 * @mutant s/sor1_be32(cells + 4)/sor1_be32(cells)/
 * @mutant s/from + 8u/from + 4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_cells_send72(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x0104B2u, call, "sor1_cells_send72", 0u)
