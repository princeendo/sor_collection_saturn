/*
 * $00AD18 sor1_ground_x: the object A0, the step D1; the kind D7, its height D6.
 *
 * @sweep FFFF00 0 0  --setreg D1 8000
 * @sweep FFFF00 0 0  --setreg D1 40
 * @sweep FFFF00 0 0  --setreg D1 FFE0
 * @mutant s/(object, dx, 0u, 0u, height); }/(object, 0u, 0u, 0u, height); }/
 * @mutant s/(object, dx, 0u, 0u, height); }/(object, dx, 16u, 0u, height); }/
 * @mutant s/(object, dx, 0u, 0u, height); }/(object, dx, 0u, 0x4000u, height); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t height;
    const uint8_t kind = sor1_ground_x(in->a[0], (uint16_t)in->d[1], &height);
    return kind == (ref->end.d[7] & 0xFFFFu) && height == (ref->end.d[6] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x00AD18u, call, "sor1_ground_x", 0u)
