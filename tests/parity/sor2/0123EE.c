/*
 * $0123EE sor2_kind36_holding_state: the enemy in A2, the dispatcher's D3.B (for $004FB2). The dispatcher reads no register it leaves.
 *
 * @from 75300
 * @every 1
 * @unreplayable
 * @mutant s/ANIM_LET_GO = 0x38u/ANIM_LET_GO = 0x3Au/
 * @mutant s/STATE_LET_GO = 0x1Eu/STATE_LET_GO = 0x20u/
 * @mutant s/OBJ_FLAGS_49) \& 0x10u) == 0u) {/OBJ_FLAGS_49) \& 0x10u) != 0u) {/
 * @mutant s/(uint8_t)(wait - 1u)/(uint8_t)(wait - 2u)/
 * @mutant s/sor2_enemy_hit_test(self, d3);//
 * @mutant s/OBJ_COUNT_D0) - 1u)/OBJ_COUNT_D0) - 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind36_holding_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0123EEu, call, "sor2_kind36_holding_state", 2u)
