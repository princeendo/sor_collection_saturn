/*
 * $001C2E sor1_animation_own: the object A0, the animation D0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB851 00 --set8 FFB8D1 00
 * @mutant s/0x51u, 1u/0x51u, 0u/
 * @mutant s/    sor1_frame_time(object);/    ;/
 * @mutant s/object + 4u), offset/object + 4u), 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_animation_own(in->a[0], (uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x001C2Eu, call, "sor1_animation_own", 0u)
