/*
 * $015882 sor2_barbon_drop: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $014DB2 state $30), which reads no register
 * it leaves.
 *
 * @every 1
 * @mutant s/enter(self, 0x32u, 0x1Eu);/enter(self, 0x32u, 0x1Cu);/
 * @mutant s/clr8(self + OBJ_TAG, 0x80u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_drop(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015882u, call, "sor2_barbon_drop", 2u)
