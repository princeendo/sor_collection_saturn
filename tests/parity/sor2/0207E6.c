/*
 * $0207E6 sor2_kind32_attack_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01F626 state $28), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * @route 1p-brawl
 * @from 155000
 * @every 1
 * @unreplayable
 * @mutant s/sor2_w16(self + OBJ_50, 2u);/sor2_w16(self + OBJ_50, 3u);/
 * @mutant s/sor2_enemy_attack(self, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_attack_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0207E6u, call, "sor2_kind32_attack_state", 2u)
