/*
 * $006A98 sor1_pickup_tile_4: the object A0; the tile D1.
 *
 * @mutant s/| 0x10u/| 0x00u/
 * @mutant s/return sor1_pickup_tile();/return 0u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_pickup_tile_4(in->a[0]) == (ref->end.d[1] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x006A98u, call, "sor1_pickup_tile_4", 0u)
