/*
 * $00F03A sor2_enemy_attack: the enemy in A2, the dispatcher's D3.B. Its dispatcher reads no register it leaves; work RAM and the sound requests are compared.
 *
 * @every 18
 * @unreplayable
 * @sweep 0E -6 6 --step 2 --setreg D3 55 --set8 1E 00
 * @mutant s/sor2_enemy_hit_test(self, d3);/sor2_enemy_hit_test(self, (uint8_t)(d3 + 1u));/
 * @mutant s/if (!last_frame(self)) {/if (last_frame(self)) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_attack(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00F03Au, call, "sor2_enemy_attack", 2u)
