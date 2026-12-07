/*
 * $020A08 sor2_kind58_aim_throw: the enemy in A2. Its caller reads no register it leaves;
 * work RAM is compared.
 *
 * @every 1
 * @from 40100
 * @mutant s/sor2_random_below(0x0140u)/sor2_random_below(0x0120u)/
 * @mutant s/0x00B80000u/0x00B00000u/
 * @mutant s/0x0500) << 4));/0x0500) << 3));/
 * @mutant s/0x0050u/0x0051u/
 * @mutant s/tz -= sor2_r32(self + OBJ_Z);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind58_aim_throw(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x020A08u, call, "sor2_kind58_aim_throw", 2u)
