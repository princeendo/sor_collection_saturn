/*
 * $01639C sor2_signal_start: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $016350 state $14), which reads no register it leaves.
 *
 * @every 1
 * @sweep CE 0 4 --set8 CE 00 --set8 CF 00
 * @sweep CE 0 0 --set8 CE 00 --set8 CF 04
 * @sweep DF 0 0 --set8 DF 0A
 * @sweep DF 0 0 --set8 DF 0B
 * @mutant s/0x0163F6u, 0x0Au/0x0163F8u, 0x0Au/
 * @mutant s/0x0163F6u, 0x0Au/0x0163F6u, 0x09u/
 * @mutant s/enter(self, 0x24u, 0x00u);/enter(self, 0x24u, 0x02u);/
 * @mutant s/enter(self, 0x16u, 0x06u);/enter(self, 0x16u, 0x04u);/
 * @mutant s/clr8(self + OBJ_FLAGS_49, 0x80u);/clr8(self + OBJ_FLAGS_49, 0x40u);/
 * @mutant s/enter(self, 0x02u, 0x00u);/enter(self, 0x04u, 0x00u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_signal_start(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01639Cu, call, "sor2_signal_start", 2u)
