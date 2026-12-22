/*
 * $0104B6 sor1_tile_send2: the tiles A1; callers go on from A1. A2 is the data port.
 *
 * @mutant s/sor1_tile_send(sor1_tile_send(tile))/sor1_tile_send(tile)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_tile_send2(in->a[1]) == ref->end.a[1];
}

SOR1_PARITY_ENTRY(0x0104B6u, call, "sor1_tile_send2", 0u)
