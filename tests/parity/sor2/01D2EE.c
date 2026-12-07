/*
 * $01D2EE sor2_kind20_fall_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, kind $14's table $01C110), which reads no register
 * it leaves.
 *
 * @from 73000
 * @every 1
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 EF --set8 37 00 --or8 FFEF49 FF
 * @mutant s/v + GRAVITY/v + 0x2000u/
 * @mutant s/or8(self + OBJ_FLAGS_DE, 0x10u);//
 * @mutant s/sor2_w8(held + OBJ_FLAGS_49, 0u);//
 * @mutant s/    sor2_w8(self + OBJ_FLAGS_1E, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_fall_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D2EEu, call, "sor2_kind20_fall_state", 2u)
