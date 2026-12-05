/*
 * $00F1E8 sor2_enemy_move5: the enemy in A2. Its callers read no register
 * or flag it leaves; work RAM is compared.
 *
 * @every 3
 * @mutant s/sor2_w16(self + OBJ_MOVE, 5u);/sor2_w16(self + OBJ_MOVE, 4u);/
 * @mutant s/draw(self, 0xFBu, 0xFAu)/draw(self, 0xFAu, 0xFBu)/
 * @mutant s/draw(self, 0xF9u, 0xF8u)/draw(self, 0xF9u, 0xF9u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_move5(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00F1E8u, call, "sor2_enemy_move5", 2u)
