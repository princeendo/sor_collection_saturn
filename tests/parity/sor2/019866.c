/*
 * $019866 sor2_kind30_holding_state: the enemy in A2, the dispatcher's D3.B (for $004FB2). The dispatcher reads no register it leaves.
 *
 * @from 81400
 * @every 1
 * @unreplayable
 * @sweep FFFC22 0 0 --set8 4A 00 --or8 1E 01 --set8 D0 00 --set8 D1 01 --or8 FFEF49 10 --or8 FFF049 10
 * @mutant s/ANIM_LET_GO = 0x34u/ANIM_LET_GO = 0x36u/
 * @mutant s/STATE_LET_GO = 0x1Eu/STATE_LET_GO = 0x20u/
 * @mutant s/OBJ_FLAGS_49) \& 0x10u) == 0u) {/OBJ_FLAGS_49) \& 0x10u) != 0u) {/
 * @mutant s/(uint8_t)(wait - 1u)/(uint8_t)(wait - 2u)/
 * @mutant s/sor2_enemy_hit_test(self, d3);//
 * @mutant s/OBJ_COUNT_D0) - 1u)/OBJ_COUNT_D0) - 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_holding_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x019866u, call, "sor2_kind30_holding_state", 2u)
