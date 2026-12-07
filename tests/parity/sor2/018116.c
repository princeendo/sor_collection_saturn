/*
 * $018116 sor2_kind22_recover_18116: the enemy in A2, from kind $22's state
 * table (the pass reads nothing it leaves); work RAM is compared.
 *
 * @from 42980
 * @every 1
 * @sweep 1E 0 0 --set8 1E 01
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u)/sor2_w16(self + OBJ_STATE, 4u)/
 * @mutant s/if ((sor2_r8(self + OBJ_ANIM_DONE) \& 1u) != 0u) back_to_state2(self);/if ((sor2_r8(self + OBJ_ANIM_DONE) \& 2u) != 0u) back_to_state2(self);/
 * @mutant s/sor2_w16(self + OBJ_D0, 0u)/sor2_w16(self + OBJ_D0, 1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_recover_18116(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x018116u, call, "sor2_kind22_recover_18116", 2u)
