/*
 * $00EC22 sor2_enemy_hold_free: the enemy in A2. Its callers read no register it leaves; work RAM is compared.
 *
 * @every 1
 * @join-every 1
 * @sweep 5E 1 3
 * @mutant s/or8(self + OBJ_FLAGS_49, 0x80u);/or8(self + OBJ_FLAGS_49, 0x40u);/
 * @mutant s/sor2_w16(self + OBJ_HEIGHT, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_hold_free(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00EC22u, call, "sor2_enemy_hold_free", 2u)
