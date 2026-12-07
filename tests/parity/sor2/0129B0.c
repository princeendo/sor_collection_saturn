/*
 * $0129B0 sor2_kind38_swing_state: enemy kind $26 in A2 and the dispatcher's
 * D3.B, from its state table (the pass reads nothing it leaves); work
 * RAM and the hit test's port writes are compared.
 *
 * @every 1
 * @from 61700
 * @sweep FFFC22 0 0 --or8 1E 01 --max 32
 * @sweep FFFC22 0 0 --or8 49 04 --max 32
 * @mutant s/OBJ_FRAME_END) \& 1u) == 0u) {/OBJ_FRAME_END) \& 2u) == 0u) {/
 * @mutant s/if (sor2_hit_reaction(self)) return;//
 * @mutant s/sor2_enemy_hit_test(self, d3);//
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_swing_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0129B0u, call, "sor2_kind38_swing_state", 2u)
