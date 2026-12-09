/*
 * $01D4C2 sor2_kind20_lurk: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $01C110 state $22); work RAM and D3.B (handed on with
 * +$DE bit 4) are compared.
 *
 * @from 20100
 * @every 2
 * @sweep FFFC22 -96 96 --step 4 --max 32
 * @sweep 20 0 96 --step 2 --set8 20 00 --set8 21 00 --set8 FFEF20 04 --set8 FFEF21 00 --set8 FFF020 04 --set8 FFF021 00 --set8 FFFC22 00 --set8 FFFC23 00 --max 16
 * @mutant s/WAKE_RANGE_X = 0x60u/WAKE_RANGE_X = 0x50u/
 * @mutant s/WAKE_SCREEN_X = 0x20;/WAKE_SCREEN_X = 0x30;/
 * @mutant s/STATE_WOKEN = 0x34u/STATE_WOKEN = 0x36u/
 * @mutant s/set8(self + OBJ_FLAGS_DE, 0x10u);//
 * @mutant s/d3 = sor2_target_d3(t);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind20_lurk(in->a[2], (uint8_t)in->d[3]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x01D4C2u, call, "sor2_kind20_lurk", 2u)
