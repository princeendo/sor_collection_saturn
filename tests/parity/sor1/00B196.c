/*
 * $00B196 sor1_state_next: the object A0, the table A1, the animation D0, the tile D1. No result.
 *
 * @sweep FFFF00 0 0 --setreg D1 A5B6
 * @sweep FFFF00 0 0 --set8 30 FF
 * @mutant s/0x30u) + 1u/0x30u) + 2u/
 * @mutant s/animations, offset, tile);/animations, offset, 0u);/
 * @mutant s/sor1_animation_set(object, animations, offset, tile);/sor1_animation_set(object, animations, 0u, tile);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_next(in->a[0], in->a[1], (uint16_t)in->d[0], (uint16_t)in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B196u, call, "sor1_state_next", 0u)
