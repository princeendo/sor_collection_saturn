/*
 * $01BDA6 sor2_kind22_recover_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, kind $16's table $01A976), which reads no register
 * it leaves.
 *
 * @from 33910
 * @every 1
 * @mutant s/if (last_frame(self)) stand(self);/stand(self);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_recover_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BDA6u, call, "sor2_kind22_recover_state", 2u)
