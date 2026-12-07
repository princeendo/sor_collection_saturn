/*
 * $01722A sor2_kind24_chain_head_state: the item object in A2. The item
 * pass reads no register it leaves.
 *
 * @from 52400
 * @every 12
 * @sweep FFFC22 0 0 --set8 4C 00 --set8 4D 01 --set8 49 FF --set8 1E FF
 * @sweep FFFC22 0 0 --set8 4C 00 --set8 4D 02
 * @mutant s/if (left == 0u) {/if (left == 1u) {/
 * @mutant s/sor2_w8(self + OBJ_FLAGS_49, 0u);//
 * @mutant s/sor2_w8(self + OBJ_FLAGS_1E, 0u);//
 * @mutant s/CHAIN_STEPS = 6u/CHAIN_STEPS = 5u/
 * @mutant s/sor2_r16(self + OBJ_Y) + 1u/sor2_r16(self + OBJ_Y) + 2u/
 * @mutant s/sor2_w32(self + OBJ_X, sor2_r32(owner + OBJ_X));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_chain_head_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01722Au, call, "sor2_kind24_chain_head_state", 2u)
