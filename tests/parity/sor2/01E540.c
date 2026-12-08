/*
 * $01E540 sor2_kind2c_broke_free_state: kind $2C in A2 and the pass's
 * D3.B (for $004FB2), from its state table (the pass reads no register
 * it leaves); work RAM is compared. No M2.2a route runs it:
 * 1p-kind2c-jump-hold walks into a kind $2C in Stage 7 and holds it
 * without blows until the grip runs out ($01E4D6, state $22). The sweep
 * sets +$1E bit 0 (the animation's end) on the first captures.
 *
 * @route 1p-kind2c-jump-hold
 * @from 149100
 * @every 1
 * @sweep 1E 0 0 --or8 1E 01 --max 32
 * @mutant s/OBJ_STATE, 0x0002u/OBJ_STATE, 0x0004u/
 * @mutant s/HIT_ANIM = 0x001Au/HIT_ANIM = 0x001Bu/
 * @mutant s/sor2_enemy_hit_test(self, d3);//
 * @mutant s/sor2_w16(self + OBJ_COUNT, 0u);//
 * @mutant s/OBJ_FLAGS_49) \& 0x02u/OBJ_FLAGS_49) \& 0x01u/
 * @mutant s/OBJ_ANIM_END) \& 0x01u/OBJ_ANIM_END) \& 0x02u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind2c_broke_free_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E540u, call, "sor2_kind2c_broke_free_state", 2u)
