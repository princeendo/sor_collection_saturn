/*
 * $01E21C sor2_chain_place_y: the object in A2, the chain slot in A0, the
 * offset in D0.W. Its caller reads A0 afterwards (compared here: it is
 * not changed) and no other register.
 *
 * @route 1p-kind2c-jump-hold
 * @from 149100
 * @every 6
 * @mutant s/PART_Y_OFFSET = 0x0044u/PART_Y_OFFSET = 0x0045u/
 * @mutant s/(0u - off) + sor2_r32/off + sor2_r32/
 * @mutant s/<< 16;/<< 15;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    sor2_chain_place_y(in->a[2], in->a[0], (uint16_t)in->d[0]);
    return in->a[0] == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x01E21Cu, call, "sor2_chain_place_y", 2u)
