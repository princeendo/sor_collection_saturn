/*
 * $00F212 sor2_enemy_move6: the enemy in A2. Its callers read no register it leaves; work RAM is compared.
 *
 * @every 1
 * @join-every 1
 * @mutant s/sor2_random_below(3u) - 1u/sor2_random_below(3u) - 2u/
 * @mutant s/sor2_w16(self + 0xD6u, 0x18u);/sor2_w16(self + 0xD6u, 0x19u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_move6(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00F212u, call, "sor2_enemy_move6", 2u)
