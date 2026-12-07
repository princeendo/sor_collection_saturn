/*
 * $013382 sor2_kind38_free: the enemy in A2. Its callers ($0132DA,
 * $013378, $013306's branch) read no register it leaves.
 *
 * @route 1p-brawl
 * @from 80400
 * @every 1
 * @sweep C4 1 1 --max 1
 * @mutant s/sor2_w16(self + OBJ_C4, 0u);//
 * @mutant s/sor2_w8(self + OBJ_C3, 0u);/sor2_w8(self + OBJ_C3, 1u);/
 * @mutant s/sor2_enemy_hold_free(self);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_free(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x013382u, call, "sor2_kind38_free", 2u)
