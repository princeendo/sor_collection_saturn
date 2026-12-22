/*
 * $016886 sor1_type_offsets: the object A0, the row D6; D1 and D2. Every X in the table is above 0, so its sign has no mutant.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 55 --setreg A0 FFD900 --setreg D6 0
 * @sweep FFFF00 0 0 --set8 FFD900 55 --setreg A0 FFD900 --setreg D6 8
 * @sweep FFFF00 0 0 --set8 FFD900 55 --setreg A0 FFD900 --setreg D6 18
 * @sweep FFFF00 0 0 --set8 FFD900 55 --setreg A0 FFD900 --setreg D6 20
 * @sweep FFFF00 0 0 --set8 FFD900 56 --setreg A0 FFD900 --setreg D6 0
 * @sweep FFFF00 0 0 --set8 FFD900 56 --setreg A0 FFD900 --setreg D6 8
 * @sweep FFFF00 0 0 --set8 FFD900 56 --setreg A0 FFD900 --setreg D6 18
 * @sweep FFFF00 0 0 --set8 FFD900 56 --setreg A0 FFD900 --setreg D6 20
 * @sweep FFFF00 0 0 --set8 FFD900 57 --setreg A0 FFD900 --setreg D6 0
 * @sweep FFFF00 0 0 --set8 FFD900 57 --setreg A0 FFD900 --setreg D6 8
 * @sweep FFFF00 0 0 --set8 FFD900 57 --setreg A0 FFD900 --setreg D6 18
 * @sweep FFFF00 0 0 --set8 FFD900 57 --setreg A0 FFD900 --setreg D6 20
 * @sweep FFFF00 0 0 --set8 FFD900 58 --setreg A0 FFD900 --setreg D6 0
 * @sweep FFFF00 0 0 --set8 FFD900 58 --setreg A0 FFD900 --setreg D6 8
 * @sweep FFFF00 0 0 --set8 FFD900 58 --setreg A0 FFD900 --setreg D6 18
 * @sweep FFFF00 0 0 --set8 FFD900 58 --setreg A0 FFD900 --setreg D6 20
 * @mutant s/- 0x55u) \* 2u/- 0x56u) * 2u/
 * @mutant s/height = (uint16_t)(int16_t)(int8_t)/height = (uint16_t)(int16_t)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t x, height;
    sor1_type_offsets(in->a[0], (uint16_t)in->d[6], &x, &height);
    return x == (ref->end.d[1] & 0xFFFFu) && height == (ref->end.d[2] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x016886u, call, "sor1_type_offsets", 0u)
