/*
 * $01C07A sor2_kind16_anim_end_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01A976), which reads no register it leaves.
 *
 * @from 73000
 * @every 1
 * @sweep FFFC22 0 0 --or8 1E 01
 * @mutant s/OBJ_FLAGS_1E) \& 0x01u) != 0u/OBJ_FLAGS_1E) \& 0x01u) == 0u/
 * @mutant s/sor2_w16(self + OBJ_WAIT, 0u);//
 * @mutant s/OBJ_STATE, 2u/OBJ_STATE, 4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind16_anim_end_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01C07Au, call, "sor2_kind16_anim_end_state", 2u)
