/*
 * $01830E sor2_kind22_wake_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01751C), which reads no register it leaves.
 *
 * @from 41600
 * @every 1
 * @sweep FFFC22 -96 96 --step 8 --max 32
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 01 --set8 AB 34
 * @sweep 20 -512 512 --step 8 --max 8
 * @mutant s/WAKE_SCREEN_X = 0x0100;/WAKE_SCREEN_X = 0x00F0;/
 * @mutant s/WAKE_RANGE_X = 0x40u/WAKE_RANGE_X = 0x30u/
 * @mutant s/0x20u));/0x22u));/
 * @mutant s/OBJ_STATE, 0x34u/OBJ_STATE, 0x36u/
 * @mutant s/sor2_w32(self + OBJ_SPEED_AA, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_wake_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01830Eu, call, "sor2_kind22_wake_state", 2u)
