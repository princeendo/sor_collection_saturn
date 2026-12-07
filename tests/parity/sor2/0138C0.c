/*
 * $0138C0 sor2_kind26_wait_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $012948 state $2A), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * @from 60100
 * @every 1
 * @mutant s/WAKE_RANGE_X = 0x90u/WAKE_RANGE_X = 0x80u/
 * @mutant s/or8(self + OBJ_FLAGS_49, 0x80u);/or8(self + OBJ_FLAGS_49, 0x40u);/
 * @mutant s/clear8(self + OBJ_FLAGS_DE, 0x01u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind26_wait_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0138C0u, call, "sor2_kind26_wait_state", 2u)
