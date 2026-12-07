/*
 * $017190 sor2_enemy_shot: the enemy in A2 and the chain's first slot in A0
 * (its caller $017164 passes the enemy's +$AA). Its caller reads no
 * register it leaves; work RAM is compared.
 * Calls that end in sound request $043C and that no replay finishes
 * are skipped (@unreplayable).
 *
 * @from 52500
 * @unreplayable
 * @every 1
 * @mutant s/sor2_w16(self + OBJ_WAIT, 6u);/sor2_w16(self + OBJ_WAIT, 5u);/
 * @mutant s/0xFFC00000u);/0xFFD00000u);/
 * @mutant s/dx = 0u - dx;/dx = dx;/
 * @mutant s/<< 5);/<< 4);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_shot(in->a[2], in->a[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x017190u, call, "sor2_enemy_shot", 2u)
