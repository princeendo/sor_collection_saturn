/*
 * $01724C sor1_animations_set: the object A1, its animations D2, the animation D0. No result.
 *
 * @mutant s/object + 4u, animations/object + 4u, 0u/
 * @mutant s/sor1_animation_start(object, animations, offset)/sor1_animation_start(object, animations, 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_animations_set(in->a[1], in->d[2], (uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x01724Cu, call, "sor1_animations_set", 0u)
