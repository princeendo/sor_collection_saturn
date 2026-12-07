/*
 * $01CFF8 sor2_kind14_defeated: the enemy in A2. The dispatcher reads no
 * register it leaves; work RAM and the sound requests are compared.
 *
 * @every 1
 * @from 17000
 * @mutant s/!= 0u) sor2_kind14_split_twin(self); \/\* .01D03C/== 0x5Au) sor2_kind14_split_twin(self); \/\/ 01D03C/
 * @mutant s/^    sor2_enemy_defeated(self);/    sor2_enemy_knocked_down(self);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_defeated(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CFF8u, call, "sor2_kind14_defeated", 2u)
