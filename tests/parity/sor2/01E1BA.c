/*
 * $01E1BA sor2_chain_next_x: the object in A2, the chain slot in A0, the
 * offset in D0.W. Its callers read the returned slot (A0), compared
 * here, and no other register.
 *
 * @route 2p-ms-air
 * @from 111000
 * @every 1
 * @mutant s/PART_X_OFFSET = 0x000Au/PART_X_OFFSET = 0x000Bu/
 * @mutant s/<< 5);/<< 4);/
 * @mutant s/== 0u) off = 0u - off/!= 0u) off = 0u - off/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_chain_next_x(in->a[2], in->a[0], (uint16_t)in->d[0]) == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x01E1BAu, call, "sor2_chain_next_x", 2u)
