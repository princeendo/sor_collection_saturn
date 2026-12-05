/*
 * $0157CA sor2_barbon_guard_slide: Barbon in A2, from his state
 * table (the pass reads nothing it leaves); work RAM is compared.
 *
 * @every 1
 * @mutant s/speed - 0x7000u/speed - 0x6000u/
 * @mutant s/OBJ_MOVE, 7u);/OBJ_MOVE, 6u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_guard_slide(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0157CAu, call, "sor2_barbon_guard_slide", 2u)
