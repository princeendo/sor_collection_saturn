/*
 * $0142E8 sor2_kind8_wait_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $013A5A state $24), which reads no register
 * it leaves.
 *
 * @every 1
 * @sweep FFFC22 -96 96 --step 4 --max 32
 * @sweep FFFC22 -96 96 --step 4 --set8 CE 00 --set8 CF 01 --max 32
 * @sweep D0 0 2 --set8 D0 00 --set8 D1 00 --set8 CE 00 --set8 CF 00 --max 32
 * @sweep FFFC22 0 120 --step 2 --set8 20 01 --set8 21 00 --set8 FFEF20 04 --set8 FFEF21 00 --set8 FFF020 04 --set8 FFF021 00 --set8 FFFC22 FF --set8 FFFC23 00 --set8 CE 00 --set8 CF 01 --max 16
 * @mutant s/WAKE_RANGE_X = 0x60u/WAKE_RANGE_X = 0x50u/
 * @mutant s/sor2_w16(self + OBJ_CROUCH, 0x14u);/sor2_w16(self + OBJ_CROUCH, 0x15u);/
 * @mutant s/set_anim(self, 0x1Au);/set_anim(self, 0x18u);/
 * @mutant s/OBJ_STATE, 0x26u/OBJ_STATE, 0x24u/
 * @mutant s/WAKE_SCREEN_X = 0x40;/WAKE_SCREEN_X = 0x30;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind8_wait_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0142E8u, call, "sor2_kind8_wait_state", 2u)
