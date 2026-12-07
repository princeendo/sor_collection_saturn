/*
 * $01D436 sor2_twin_wait_hit: the enemy in A2. The dispatcher reads no register it leaves;
 * work RAM is compared.
 *
 * @every 1
 * @from 22000
 * @mutant s/(sor2_r8(other + OBJ_HIT) \& 0x10u)/(sor2_r8(other + OBJ_HIT) \& 0x20u)/
 * @mutant s/0x000Bu/0x000Au/
 * @mutant s/(uint8_t)(r + base)/(uint8_t)(r + base + 1u)/
 * @mutant s/if (n != 0u) return;/if (n == 0u) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_twin_wait_hit(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D436u, call, "sor2_twin_wait_hit", 2u)
