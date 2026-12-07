/*
 * $020B16 sor2_kind58_fly_back_state: the enemy in A2. The dispatcher reads no register it leaves.
 *
 * @from 41000
 * @every 1
 * @mutant s/ANIM_START = 0x30u/ANIM_START = 0x31u/
 * @mutant s/(sor2_r8(self + OBJ_ANIM_END) ^ 0x10u)/(sor2_r8(self + OBJ_ANIM_END))/
 * @mutant s/STATE_START = 0x02u/STATE_START = 0x04u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind58_fly_back_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x020B16u, call, "sor2_kind58_fly_back_state", 2u)
