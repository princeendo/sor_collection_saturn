/*
 * $015E32 sor2_electra_wait: Electra in A2, from her state table
 * (the pass reads nothing it leaves); work RAM is compared.
 *
 * @every 2
 * @mutant s/t.dx > 0x60u/t.dx > 0x5Fu/
 * @mutant s/SPAWN_NEXT) + 1u, 1u) == section) return;/SPAWN_NEXT) + 1u, 1u) != section) return;/
 * @mutant s/set_anim(self, 6u)/set_anim(self, 4u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_electra_wait(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015E32u, call, "sor2_electra_wait", 2u)
