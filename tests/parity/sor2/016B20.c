/*
 * $016B20 sor2_signal_lurk_d3: the enemy in A2, D3.B, from the enemy
 * dispatcher ($00DDE6, table $016350 state $26), which hands the D3.B it
 * leaves to the next handler with +$DE bit 4 set; work RAM and D3.B are
 * compared.
 *
 * @every 1
 * @sweep FFFC22 -96 96 --step 4 --max 32
 * @sweep FFFC22 -160 160 --step 4 --max 32
 * @sweep FFFC22 0 120 --step 2 --set8 20 01 --set8 21 00 --set8 FFEF20 04 --set8 FFEF21 00 --set8 FFF020 04 --set8 FFF021 00 --set8 FFFC22 FF --set8 FFFC23 00 --max 16
 * @sweep 20 -100 100 --step 2 --set8 20 01 --set8 21 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFFC22 00 --set8 FFFC23 00 --max 16
 * @mutant s/WAKE_RANGE_X = 0x40u/WAKE_RANGE_X = 0x30u/
 * @mutant s/set8(self + OBJ_FACING, 0x01u);//
 * @mutant s/sor2_w16(self + OBJ_WAIT, 0x14u);/sor2_w16(self + OBJ_WAIT, 0x15u);/
 * @mutant s/WAKE_SCREEN_X = 0x40;/WAKE_SCREEN_X = 0x50;/
 * @mutant s/d3 = sor2_target_d3(t);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_signal_lurk_d3(in->a[2], (uint8_t)in->d[3]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x016B20u, call, "sor2_signal_lurk_d3", 2u)
