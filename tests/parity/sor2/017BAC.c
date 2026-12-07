/*
 * $017BAC sor2_kind22_wait_to_wake: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01751C state $16), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * @from 89800
 * @every 1
 * @sweep FFFC22 -96 96 --step 4 --max 32
 * @sweep FFFC22 -2400 0 --step 4 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --max 8
 * @mutant s/WAKE_SCREEN_X = 0x10;/WAKE_SCREEN_X = 0x20;/
 * @mutant s/WAKE_RANGE_X = 0xA0u/WAKE_RANGE_X = 0x90u/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_wait_to_wake(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x017BACu, call, "sor2_kind22_wait_to_wake", 2u)
