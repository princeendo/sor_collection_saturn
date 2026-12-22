/*
 * $0140CE sor1_tile_animation: the object A0, the tile D1, the offset D0. No result.
 *
 * @mutant s/0x0Eu, tile/0x0Eu, offset/
 * @mutant s/object + 4u), offset/object + 4u), 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_tile_animation(in->a[0], (uint16_t)in->d[1], (uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0140CEu, call, "sor1_tile_animation", 0u)
