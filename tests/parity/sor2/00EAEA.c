/*
 * $00EAEA sor2_enemy_cry2: the enemy in A2. Its callers read no register
 * it leaves; work RAM ($FFFC4C) and the sound request are compared.
 *
 * @every 1
 * @join-every 1
 * The kind sweep reaches kinds with a cry and kinds without one.
 * @sweep 0C -8 16 --step 2
 * @mutant s/(sor2_r16(self + OBJ_KIND) + 1u)/(sor2_r16(self + OBJ_KIND) + 0u)/
 * @mutant s/if (voice == 0u) return;/if (voice != 0u) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_cry2(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00EAEAu, call, "sor2_enemy_cry2", 2u)
