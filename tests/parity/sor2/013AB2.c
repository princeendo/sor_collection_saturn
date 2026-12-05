/*
 * $013AB2 sor2_kind8_start_state: the enemy in A2 and the dispatcher's
 * D3.B, from the enemy dispatcher ($00DDE6, table $013A5A state $14),
 * which reads no register it leaves.
 *
 * @every 1
 * @sweep CE 0 9 --set8 CE 00 --set8 CF 00
 * @sweep CE 0 0 --set8 CE 00 --set8 CF 09
 * @sweep DF 0 0 --set8 DF 0A
 * @sweep DF 0 0 --set8 DF 0B
 * @sweep CE 0 0 --set8 CE 00 --set8 CF 03 --set8 D4 00 --set8 D5 05 --max 64
 * @mutant s/START_LAST_ODDS = 0x0Au/START_LAST_ODDS = 0x09u/
 * @mutant s/START_ODDS = 0x013C4Au/START_ODDS = 0x013C4Cu/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x16u);/sor2_w16(self + OBJ_STATE, 0x18u);/
 * @mutant s/set_anim(self, 0x42u);/set_anim(self, 0x40u);/
 * @mutant s/sor2_w16(self + OBJ_WAIT, 0u);//
 * @mutant s/sor2_w16(obj + OBJ_BOX_66, 0x18u);//
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x22u);/sor2_w16(self + OBJ_STATE, 0x20u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind8_start_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x013AB2u, call, "sor2_kind8_start_state", 2u)
