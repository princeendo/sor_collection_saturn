/*
 * $0170F4 sor2_kind24_call: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $016B6A state $1E), which reads no register it leaves.
 *
 * @from 52400
 * @every 1
 * @sweep 1E 0 0 --or8 1E 01 --max 32
 * @mutant s/CALL_WAIT = 0x78u/CALL_WAIT = 0x79u/
 * @mutant s/LINKED_WAIT = 0x96u/LINKED_WAIT = 0x97u/
 * @mutant s/STATE_CALL = 0x20u/STATE_CALL = 0x22u/
 * @mutant s/sor2_w16(self + OBJ_D4, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_call(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0170F4u, call, "sor2_kind24_call", 2u)
