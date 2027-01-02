/*
 * $00EF62 sor2_enemy_defeat_score: the enemy in A2. Its callers read no register it leaves; work RAM is compared.
 *
 * @every 1
 * @join-every 1
 * @mutant s/hitter != PLAYER1 \&\& hitter != PLAYER2/hitter != PLAYER1/
 * @mutant s/(sor2_r16(hitter + OBJ_KOS_ALL) + 1u)/(sor2_r16(hitter + OBJ_KOS_ALL) + 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_defeat_score(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00EF62u, call, "sor2_enemy_defeat_score", 2u)
