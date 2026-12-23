/*
 * $010496 sor1_tile_send4: the tiles A1 (A2 is the data port); the end A1.
 *
 * @sweep FFFF00 0 0  --setreg A1 1A68E --setreg A2 C00000
 * @mutant s/sor1_tile_send2(sor1_tile_send2(tiles))/sor1_tile_send2(tiles)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return (sor1_tile_send4(in->a[1]) & 0xFFFFFFu) == (ref->end.a[1] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x010496u, call, "sor1_tile_send4", 0u)
