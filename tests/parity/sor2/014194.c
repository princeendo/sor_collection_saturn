/*
 * $014194 sor2_kind8_leap_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $013A5A state $20), which reads no register
 * it leaves.
 *
 * @every 5
 * @sweep 5E 0 0 --set8 5E 00 --set8 5F 20 --set8 2E FF --set8 2F FC --max 64
 * @sweep 5A 0 0 --or8 5A 01 --poke 40 1 --max 64
 * @mutant s/0x4000u/0x2000u/
 * @mutant s/(vz \& 0x80000000u) != 0u || //
 * @mutant s/sor2_w32(self + OBJ_OFFSET_X, 0u);//
 * @mutant s/self + OBJ_STATE, 2u/self + OBJ_STATE, 4u/
 * @mutant s/sor2_w32(self + OBJ_LAST_SPEED_X, sor2_r32(self + OBJ_SPEED_X));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind8_leap_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x014194u, call, "sor2_kind8_leap_state", 2u)
