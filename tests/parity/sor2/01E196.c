/*
 * $01E196 sor2_chain_spread_x: the object in A2, its slot in A0, D1.W.
 * Its callers read no register it leaves; work RAM is compared. Its
 * calls are on the 2p-ms-air route (Stage 7).
 *
 * @route 2p-ms-air
 * @from 111100
 * @every 1
 * @sweep FFFC22 0 0 --or8 0F 01
 * @mutant s/(uint16_t)(0x50u - d1 - 0x0Au)/(uint16_t)(0x50u - d1 - 0x08u)/
 * @mutant s/(uint16_t)(d >> 2)/(uint16_t)(d >> 1)/
 * @mutant s/(uint16_t)(q + q + q)/(uint16_t)(q + q)/
 * @mutant s/sor2_chain_place_x(self, part, d);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_chain_spread_x(in->a[2], in->a[0], (uint16_t)in->d[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E196u, call, "sor2_chain_spread_x", 2u)
