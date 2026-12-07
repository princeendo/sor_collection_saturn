/*
 * $0183A4 sor2_kind22_wait_anim: the enemy in A2, from kind $22's state
 * table (the pass reads nothing it leaves); work RAM is compared.
 *
 * @from 42240
 * @every 1
 * @sweep 1E 0 1 --set8 1E 01
 * @mutant s/OBJ_STATE, 0x38u)/OBJ_STATE, 0x3Au)/
 * @mutant s/OBJ_D0, 0x3Cu)/OBJ_D0, 0x3Du)/
 * @mutant s/if (!(sor2_r8(self + OBJ_ANIM_DONE)/if ((sor2_r8(self + OBJ_ANIM_DONE)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_wait_anim(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0183A4u, call, "sor2_kind22_wait_anim", 2u)
