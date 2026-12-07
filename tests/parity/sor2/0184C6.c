/*
 * $0184C6 sor2_kind34_attack_end: the object in A2. Its dispatcher reads no register it leaves; work RAM is compared.
 *
 * @from 119600
 * @every 1
 * @mutant s/if (last_frame(self)) attack_done(self);/if (!last_frame(self)) attack_done(self);/
 * @mutant s/sor2_w16(self + OBJ_D0, 0u);/sor2_w16(self + OBJ_D0, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_attack_end(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0184C6u, call, "sor2_kind34_attack_end", 2u)
