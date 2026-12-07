/*
 * $0190D6 sor2_kind30_start_state: the enemy in A2. The dispatcher reads no register it leaves.
 *
 * @from 68400
 * @every 1
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01
 * @mutant s/LEVEL_LAST = 0x0Au/LEVEL_LAST = 0x09u/
 * @mutant s/RECORDS = 0x019134u/RECORDS = 0x019154u/
 * @mutant s/HIGH_UP = 0xFF000000u/HIGH_UP = 0xFF800000u/
 * @mutant s/sor2_w16(self + OBJ_START, 0u);//
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x02u);/sor2_w16(self + OBJ_STATE, 0x04u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x26u);/sor2_w16(self + OBJ_STATE, 0x24u);/
 * @mutant s/drop_in(self, 0x28u);/drop_in(self, 0x2Au);/
 * @mutant s/set_anim(self, 0x1Eu);/set_anim(self, 0x1Cu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_start_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0190D6u, call, "sor2_kind30_start_state", 2u)
