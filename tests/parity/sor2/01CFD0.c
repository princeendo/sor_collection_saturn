/*
 * $01CFD0 sor2_twin_hit_freeze: the object in A2. Its callers read no
 * register or flag it leaves; work RAM is compared.
 *
 * @every 1
 * @from 16000
 * @mutant s/(hit \& 0x10u) == 0u/(hit \& 0x20u) == 0u/
 * @mutant s/\& ~0x20u)/\& ~0x10u)/
 * @mutant s/0x003Cu/0x003Du/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_twin_hit_freeze(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CFD0u, call, "sor2_twin_hit_freeze", 2u)
