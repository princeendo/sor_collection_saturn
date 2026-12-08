/*
 * $01E20C sor2_chain_next_y: the object in A2, the chain slot in A0, the
 * offset in D0.W. Its callers read the returned slot (A0), compared
 * here, and no other register.
 *
 * @route 1p-kind2c-jump-hold
 * @from 149100
 * @every 5
 * @mutant s/<< 5);/<< 4);/
 * @mutant s/const uint32_t part = slot_of(obj);/const uint32_t part = obj;/
 * @mutant s/PART_Y_OFFSET = 0x0044u/PART_Y_OFFSET = 0x0043u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_chain_next_y(in->a[2], in->a[0], (uint16_t)in->d[0]) == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x01E20Cu, call, "sor2_chain_next_y", 2u)
