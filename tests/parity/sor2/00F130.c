/*
 * $00F130 sor2_enemy_move1: the enemy in A2. Its callers read no register
 * or flag it leaves; work RAM is compared.
 *
 * @every 1
 * @mutant s/sor2_w16(self + OBJ_MOVE, 1u);/sor2_w16(self + OBJ_MOVE, 2u);/
 * @mutant s/sor2_random_below(8u)/sor2_random_below(4u)/
 * @mutant s/draw(self, 0xE9u, 0xE8u)/draw(self, 0xE8u, 0xE9u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_move1(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00F130u, call, "sor2_enemy_move1", 2u)
