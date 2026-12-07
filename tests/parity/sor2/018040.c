/*
 * $018040 sor2_kind34_air_state: kind $22 in A2, from its state table
 * (the pass reads no register it leaves); work RAM is compared.
 *
 * @from 42900
 * @every 1
 * @unreplayable
 * @sweep FFFC22 0 0 --or8 49 04 --max 16
 * @mutant s/if (sor2_hit_reaction(self)) return;//
 * @mutant s/    sor2_kind22_air(self);/    if (0) sor2_kind22_air(self);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_air_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x018040u, call, "sor2_kind34_air_state", 2u)
