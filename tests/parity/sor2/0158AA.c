/*
 * $0158AA sor2_barbon_leap: Barbon in A2, from the enemy dispatcher
 * ($00DDE6, kind $0E's table $014DB2), which reads no register it leaves.
 *
 * @from 117100
 * @every 1
 * @mutant s/OBJ_FRAME) == 2u) (void)leap_step(self);/OBJ_FRAME) == 1u) (void)leap_step(self);/
 * @mutant s/vz + GRAVITY/vz + 0x2000u/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_leap(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0158AAu, call, "sor2_barbon_leap", 2u)
