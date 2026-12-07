/*
 * $01D004 sor2_kind14_knocked_down: the enemy in A2. The dispatcher reads
 * no register it leaves; work RAM and the sound requests are compared.
 *
 * @every 1
 * @from 20160
 * @sweep FFFC22 0 0 --set8 CA FF
 * @mutant s/!= 0u) sor2_kind14_split_twin(self); \/\* .01D046/== 0x5Au) sor2_kind14_split_twin(self); \/\/ 01D046/
 * @mutant s/^    sor2_enemy_knocked_down(self);/    sor2_enemy_hit_reel(self);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_knocked_down(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D004u, call, "sor2_kind14_knocked_down", 2u)
