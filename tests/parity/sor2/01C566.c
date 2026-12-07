/*
 * $01C566 sor2_enemy_take_pipe: the enemy in A2. Its caller reads no
 * register or flag it leaves; work RAM is compared.
 *
 * @every 1
 * @from 18600
 * @sweep 0E 0 1
 * @mutant s/take(self, 0x0046u, 0x024Au)/take(self, 0x0046u, 0x024Bu)/
 * @mutant s/0x000Eu);/0x000Cu);/
 * @mutant s/sor2_w32(obj + OBJ_LINKED, self);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_take_pipe(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01C566u, call, "sor2_enemy_take_pipe", 2u)
