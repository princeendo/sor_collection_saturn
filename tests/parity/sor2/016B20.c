/*
 * $016B20 sor2_signal_lurk: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $016350 state $26), which reads no register
 * it leaves.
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
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_signal_lurk(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x016B20u, call, "sor2_signal_lurk", 2u)
