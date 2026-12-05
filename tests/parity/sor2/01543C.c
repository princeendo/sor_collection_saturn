/*
 * $01543C sor2_barbon_walk_right: Barbon in A2, from his state table
 * (the pass reads nothing it leaves); work RAM is compared.
 *
 * @every 1
 * @mutant s/< 0x0630u/< 0x0632u/
 * @mutant s/OBJ_X) + 2u/OBJ_X) + 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_walk_right(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01543Cu, call, "sor2_barbon_walk_right", 2u)
