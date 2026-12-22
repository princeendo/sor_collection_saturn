/*
 * $009842 sor1_direction: to (D0, D1) from (D4, D5); the octant D2, the slope D1.
 *
 * @sweep FFFF00 0 0  --setreg D0 100 --setreg D1 40 --setreg D4 40 --setreg D5 20
 * @sweep FFFF00 0 0  --setreg D0 40 --setreg D1 20 --setreg D4 100 --setreg D5 40
 * @sweep FFFF00 0 0  --setreg D0 40 --setreg D1 60 --setreg D4 60 --setreg D5 20
 * @sweep FFFF00 0 0  --setreg D0 50 --setreg D1 50 --setreg D4 20 --setreg D5 20
 * @sweep FFFF00 0 0  --setreg D0 50 --setreg D1 50 --setreg D4 50 --setreg D5 50
 * @sweep FFFF00 0 0  --setreg D0 FFF0 --setreg D1 20 --setreg D4 10 --setreg D5 20
 * @sweep FFFF00 0 0  --setreg D0 10 --setreg D1 20 --setreg D4 FFF0 --setreg D5 20
 * @sweep FFFF00 0 0  --setreg D0 10 --setreg D1 10 --setreg D4 20 --setreg D5 FFF0
 * @sweep FFFF00 0 0  --setreg D0 10 --setreg D1 FFF0 --setreg D4 40 --setreg D5 10
 * @sweep FFFF00 0 0  --setreg D0 10 --setreg D1 FFE0 --setreg D4 40 --setreg D5 FFF0
 * @sweep FFFF00 0 0  --setreg D0 60 --setreg D1 2F --setreg D4 20 --setreg D5 10
 * @mutant s/dy >= dx/dy > dx/
 * @mutant s/octant |= 1u/octant |= 0u/
 * @mutant s/octant |= 2u/octant |= 0u/
 * @mutant s/(int16_t)dy << 6/(int16_t)dy << 5/
 * @mutant s/> 0x3Fu ? 0x3Fu/> 0x3Fu ? 0x3Eu/
 * @mutant s/ \&\& (y \& 0x8000u) == 0u//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint8_t slope;
    const uint8_t octant = sor1_direction((uint16_t)in->d[0], (uint16_t)in->d[1], (uint16_t)in->d[4], (uint16_t)in->d[5], &slope);
    return octant == (ref->end.d[2] & 0xFFu) && slope == (ref->end.d[1] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x009842u, call, "sor1_direction", 0u)
