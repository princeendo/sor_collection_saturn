/*
 * $01E324 sor2_chain_place_xy: the object in A2, the chain slot in A0,
 * D0-D2 the offsets. Its caller reads A0, which it does not change, and
 * no other register.
 *
 * @from 110500
 * @every 1
 * @mutant s/dy - PART_Y_OFFSET/dy + PART_Y_OFFSET/
 * @mutant s/PART_Y_OFFSET = 0x00440000u/PART_Y_OFFSET = 0x00430000u/
 * @mutant s/dx + x_off + sor2_r32/dx - x_off + sor2_r32/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_chain_place_xy(in->a[2], in->a[0], in->d[0], in->d[1], in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E324u, call, "sor2_chain_place_xy", 2u)
