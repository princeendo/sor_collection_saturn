/*
 * $00EC54 sor2_enemy_held_behind: the enemy in A2. Its dispatcher reads no register it leaves; work RAM is compared.
 *
 * @every 2
 * @join-every 1
 * @mutant s/start_thrown(self, 0x12u)/start_thrown(self, 0x13u)/
 * @mutant s/BEHIND_ANIMS = 0x00EC82u/BEHIND_ANIMS = 0x00EC06u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_held_behind(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00EC54u, call, "sor2_enemy_held_behind", 2u)
