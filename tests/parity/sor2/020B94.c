/*
 * $020B94 sor2_kind58_knocked_state: the enemy in A2. The dispatcher reads no register it leaves.
 *
 * @from 41400
 * @every 1
 * @mutant s/PARTS_D3 = 0x09u/PARTS_D3 = 0x08u/
 * @mutant s/PARTS_X = 0x05600000u/PARTS_X = 0x05500000u/
 * @mutant s/    sor2_free_slot_chain(self);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind58_knocked_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x020B94u, call, "sor2_kind58_knocked_state", 2u)
