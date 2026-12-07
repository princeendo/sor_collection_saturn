/*
 * $0197F6 sor2_kind1e_holding: the enemy in A2, from kind $1E's state
 * table (the pass reads nothing it leaves); work RAM is compared.
 *
 * @from 81420
 * @every 1
 * @sweep D0 0 0 --set8 D0 00 --set8 D1 01
 * @sweep 48 0 0 --set8 49 00
 * @sweep 48 0 0 --set8 49 10
 * @mutant s/(count != 0u)/(count > 1u)/
 * @mutant s/>> 2) + 1u)/>> 1) + 1u)/
 * @mutant s/set_anim(self, 0x30u)/set_anim(self, 0x32u)/
 * @mutant s/OBJ_STATE, 0x16u)/OBJ_STATE, 0x18u)/
 * @mutant s/\& ~0x30u)/\& ~0x20u)/
 * @mutant s/OBJ_FLAGS_49) \& 0x10u)/OBJ_FLAGS_49) \& 0x20u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind1e_holding(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0197F6u, call, "sor2_kind1e_holding", 2u)
