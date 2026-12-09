/*
 * $01C092 sor2_kind16_lurk_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01A976 state $3A); work RAM, the sound
 * requests and D3.B (handed on with +$DE bit 4) are compared.
 *
 * @from 33400
 * @every 5
 * @sweep FFFC22 -96 96 --step 4 --max 32
 * @sweep FFFC22 -2400 0 --step 4 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --max 8
 * @mutant s/WAKE_SCREEN_X = 0x10;/WAKE_SCREEN_X = 0x20;/
 * @mutant s/WAKE_RANGE_X = 0x60u/WAKE_RANGE_X = 0x50u/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x2Cu);/sor2_w16(self + OBJ_STATE, 0x2Eu);/
 * @mutant s/| 0x20u));/| 0x22u));/
 * @mutant s/d3 = sor2_target_d3(t);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind16_lurk_state(in->a[2], (uint8_t)in->d[3]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x01C092u, call, "sor2_kind16_lurk_state", 2u)
