/*
 * $0142E8 sor2_kind8_wait_state_d3: the enemy in A2 and the dispatcher's
 * D3.B, from the enemy dispatcher ($00DDE6, table $013A5A state $24),
 * which hands the D3.B it leaves to the next handler (+$DE bit 4 is
 * always set); D3.B is compared.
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
 * @mutant /^uint8_t sor2_kind8_wait_state_d3/,/^}/s/d3 = sor2_target_d3(t);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind8_wait_state_d3(in->a[2], (uint8_t)in->d[3]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x0142E8u, call, "sor2_kind8_wait_state_d3", 2u)
