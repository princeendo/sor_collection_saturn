/*
 * $00AD30 sor1_ground: the object A0, the steps D1-D3; the kind D7, its height D6.
 *
 * @sweep FFFF00 0 0  --setreg D1 8000
 * @sweep FFFF00 0 0  --setreg D2 8000
 * @sweep FFFF00 0 0  --setreg D3 8000
 * @sweep FFFF00 0 0  --setreg D3 0000
 * @sweep FFFF00 0 0 --set8 FFA000 01 --setreg D1 8000 --setreg D2 8000
 * @mutant s/x \& 8u) != 0u ?/x \& 8u) == 0u ?/
 * @mutant s/y < \*height ? 0u : kind/kind/
 * @mutant s/z >> 3/z >> 4/
 * @mutant s/ground \* 2u, 2u/ground * 1u, 2u/
 * @mutant s/(x \& 0x8000u) != 0u) x = 0u/(x \& 0x8000u) != 0u) x = 0x400u/
 * @mutant s/(y \& 0x8000u) != 0u) y = 0u/(y \& 0x8000u) != 0u) y = 0x7000u/
 * @mutant s/(z \& 0x8000u) != 0u) z = 0u/(z \& 0x8000u) != 0u) z = 64u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t height;
    const uint8_t kind = sor1_ground(in->a[0], (uint16_t)in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3], &height);
    return kind == (ref->end.d[7] & 0xFFFFu) && height == (ref->end.d[6] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x00AD30u, call, "sor1_ground", 0u)
