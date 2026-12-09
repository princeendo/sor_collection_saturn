/*
 * $0143DC sor2_kind8_lurk_state_d3: the enemy in A2 and the dispatcher's
 * D3.B, from the enemy dispatcher ($00DDE6, table $013A5A state $2C),
 * which hands the D3.B it leaves to the next handler when +$DE bit 4 is
 * set; D3.B is compared.
 *
 * @every 1
 * @sweep FFFC22 -96 96 --step 4 --max 32
 * @sweep FFFC22 -160 160 --step 4 --max 32
 * @sweep FFFC22 0 120 --step 2 --set8 20 01 --set8 21 00 --set8 FFEF20 04 --set8 FFEF21 00 --set8 FFF020 04 --set8 FFF021 00 --set8 FFFC22 FF --set8 FFFC23 00 --max 16
 * @mutant s/DROP_RANGE_X = 0x40u/DROP_RANGE_X = 0x30u/
 * @mutant s/sor2_w8(self + OBJ_ANIM + 1u, .*$//
 * @mutant s/sor2_w16(self + OBJ_CROUCH, 0x14u);/sor2_w16(self + OBJ_CROUCH, 0x13u);/
 * @mutant s/WAKE_SCREEN_X = 0x40;/WAKE_SCREEN_X = 0x50;/
 * @mutant /^uint8_t sor2_kind8_lurk_state_d3/,/^}/s/d3 = sor2_target_d3(t);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind8_lurk_state_d3(in->a[2], (uint8_t)in->d[3]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x0143DCu, call, "sor2_kind8_lurk_state_d3", 2u)
