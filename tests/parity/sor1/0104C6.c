/*
 * $0104C6 sor1_tile_send: the tile A1; callers go on from A1. A2 is the data port.
 *
 * @mutant s/i < 32u; i += 4u/i < 28u; i += 4u/
 * @mutant s/return tile + 32u/return tile + 30u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_tile_send(in->a[1]) == ref->end.a[1];
}

SOR1_PARITY_ENTRY(0x0104C6u, call, "sor1_tile_send", 0u)
