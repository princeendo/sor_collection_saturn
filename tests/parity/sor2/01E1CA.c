/*
 * $01E1CA sor2_chain_place_x: the object in A2, the chain slot in A0, the
 * offset in D0.W. Its caller reads A0, which it does not change, and no
 * other register.
 *
 * @route 2p-ms-air
 * @from 111000
 * @every 1
 * @mutant s/PART_X_OFFSET = 0x000Au/PART_X_OFFSET = 0x000Bu/
 * @mutant s/== 0u) off = 0u - off/!= 0u) off = 0u - off/
 * @mutant s/<< 16;/<< 15;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_chain_place_x(in->a[2], in->a[0], (uint16_t)in->d[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E1CAu, call, "sor2_chain_place_x", 2u)
