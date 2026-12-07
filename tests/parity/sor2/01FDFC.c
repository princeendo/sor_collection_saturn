/*
 * $01FDFC sor2_kind32_wait_up_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01F626), which reads no register it leaves.
 *
 * @from 123700
 * @every 1
 * @sweep CE 0 2
 * @mutant s/OBJ_FLAGS_1E, 0x9Cu/OBJ_FLAGS_1E, 0x9Du/
 * @mutant s/DROP_Y = 0x00100000u/DROP_Y = 0x00080000u/
 * @mutant s/set_anim(self, 0x44u)/set_anim(self, 0x46u)/
 * @mutant s/OBJ_STATE, 0x3Au/OBJ_STATE, 0x3Cu/
 * @mutant s/set8(self + OBJ_FLAGS_DE, 0x10u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_wait_up_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01FDFCu, call, "sor2_kind32_wait_up_state", 2u)
