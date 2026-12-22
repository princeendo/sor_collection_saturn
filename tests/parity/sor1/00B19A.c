/*
 * $00B19A sor1_animation_set: the object A0, the table A1, the animation D0, the tile D1. No result.
 *
 * @sweep FFFF00 0 0  --setreg D1 A5B6
 * @mutant s/object + 4u, animations/object + 4u, 0u/
 * @mutant s/0x0Eu, tile/0x0Eu, 0u/
 * @mutant s/sor1_animation_start(object, animations, offset)/sor1_animation_start(object, animations, 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_animation_set(in->a[0], in->a[1], (uint16_t)in->d[0], (uint16_t)in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B19Au, call, "sor1_animation_set", 0u)
