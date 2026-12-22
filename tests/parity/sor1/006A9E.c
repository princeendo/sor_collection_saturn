/*
 * $006A9E sor1_pickup_tile: the tile D1, 0 in D0.
 *
 * @mutant s/0x06E0u/0x06E1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    return sor1_pickup_tile() == (ref->end.d[1] & 0xFFFFu) && ref->end.d[0] == 0u;
}

SOR1_PARITY_ENTRY(0x006A9Eu, call, "sor1_pickup_tile", 0u)
