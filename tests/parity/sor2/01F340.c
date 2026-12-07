/*
 * $01F340 sor2_kind30_thrown_state: the object in A2, from the enemy
 * dispatcher ($00DDE6, table $01E674), which reads no register it leaves.
 *
 * @from 126500
 * @every 1
 * @sweep 52 -1 1
 * @mutant s/sor2_r32(self + OBJ_X) - sor2_r32/sor2_r32(self + OBJ_X) + sor2_r32/
 * @mutant s/if (frames != 0u) return;/if (frames != 1u) return;/
 * @mutant s/sor2_w8(self + OBJ_FLAGS_1E, 0u);//
 * @mutant s/sor2_w8(self + OBJ_HIT, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_thrown_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01F340u, call, "sor2_kind30_thrown_state", 2u)
