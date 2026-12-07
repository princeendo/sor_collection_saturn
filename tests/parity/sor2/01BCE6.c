/*
 * $01BCE6 sor2_kind22_leap: the enemy in A2. The dispatcher reads no register it leaves;
 * work RAM is compared.
 *
 * @every 1
 * @from 34100
 * @sweep 0E 0 1
 * @mutant s/0xFFF90000u/0xFFF80000u/
 * @mutant s/0x0020u);/0x0022u);/
 * @mutant s/OBJ_FACING) \& 0x01u) == 0u)/OBJ_FACING) \& 0x01u) != 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_leap(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BCE6u, call, "sor2_kind22_leap", 2u)
