/*
 * $01559C sor2_barbon_piece: the previous piece in A1, Barbon in A5,
 * the speed table in A4, the offsets D0, D1, frame D2.W, state D3.W,
 * speeds D4, D5. Its caller ($0154A8) reads A1, which is compared, and
 * reloads the rest.
 *
 * @every 1
 * @mutant s/0x252Au/0x2529u/
 * @mutant s/(frame \* 2u)/(frame * 4u)/
 * @mutant s/>> 5))/>> 4))/
 * @mutant s/sor2_w32(speeds + 4u, vy)/sor2_w32(speeds + 4u, vx)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint32_t r = sor2_barbon_piece(in->a[1], in->a[5], in->a[4], in->d[0], in->d[1], (uint16_t)in->d[2],
                                         (uint16_t)in->d[3], in->d[4], in->d[5]);
    return r == ref->end.a[1];
}

SOR2_PARITY_ENTRY(0x01559Cu, call, "sor2_barbon_piece", 2u)
