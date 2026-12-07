/*
 * $01D49A sor2_twin_wait_last: the enemy in A2. The dispatcher reads no register it leaves;
 * work RAM is compared.
 *
 * @every 1
 * @from 21400
 * @sweep FFF100 0 0 --set8 FFF100 00 --set8 FFF101 00
 * @sweep FFF100 0 0 --or8 FFF101 02
 * @mutant s/if (sor2_r16(ENEMY_LAST) != 0u) return;//
 * @mutant s/OBJ_FLAGS_DE) \& ~0x01u)/OBJ_FLAGS_DE) \& ~0x02u)/
 * @mutant s/sor2_r8(self + OBJ_HIT) | 0x80u));/sor2_r8(self + OBJ_HIT) | 0x40u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_twin_wait_last(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D49Au, call, "sor2_twin_wait_last", 2u)
