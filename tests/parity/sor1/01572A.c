/*
 * $01572A sor1_both_animation: the object A0, the tile D1, the animation D0. No result.
 *
 * @sweep FFFF00 0 0  --set8 9 00 --set8 1C 80 --set8 1D 00
 * @sweep FFFF00 0 0  --set8 9 02 --set8 1C 00 --set8 1D 01
 * @mutant s/^    sor1_tile_animation(object, tile, offset);$//
 * @mutant s/^    sor1_both_face(object);$/    (void)object;/
 * @mutant s/(object, tile, offset);$/(object, 0u, offset);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_both_animation(in->a[0], (uint16_t)in->d[1], (uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x01572Au, call, "sor1_both_animation", 0u)
