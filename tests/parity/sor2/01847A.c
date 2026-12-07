/*
 * $01847A sor2_kind34_drop_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, kind $22's table $01751C), which reads no register
 * it leaves.
 *
 * @from 119590
 * @every 1
 * @mutant s/set_anim(self, 0x1Au);/set_anim(self, 0x1Cu);/
 * @mutant s/vz + GRAVITY/vz + 0x2000u/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x40u);/sor2_w16(self + OBJ_STATE, 0x42u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_drop_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01847Au, call, "sor2_kind34_drop_state", 2u)
