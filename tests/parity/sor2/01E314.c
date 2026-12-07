/*
 * $01E314 sor2_chain_next_xy: the object in A2, the chain slot in A0,
 * D0-D2 the offsets. Its callers read the returned slot (A0), compared
 * here, and no other register.
 *
 * @from 110500
 * @every 1
 * @mutant s/dy - PART_Y_OFFSET/dy + PART_Y_OFFSET/
 * @mutant s/<< 5);/<< 4);/
 * @mutant s/dx + x_off + sor2_r32/dx - x_off + sor2_r32/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_chain_next_xy(in->a[2], in->a[0], in->d[0], in->d[1], in->d[2]) == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x01E314u, call, "sor2_chain_next_xy", 2u)
