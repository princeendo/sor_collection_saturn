/*
 * $010F6A sor1_colour_kept: D0 in and out.
 *
 * @sweep FFFF00 0 0  --setreg D0 0
 * @sweep FFFF00 0 0  --setreg D0 1
 * @sweep FFFF00 0 0  --setreg D0 2
 * @sweep FFFF00 0 0  --setreg D0 B
 * @sweep FFFF00 0 0  --setreg D0 C
 * @sweep FFFF00 0 0  --setreg D0 D
 * @sweep FFFF00 0 0  --setreg D0 E
 * @mutant s/== 1u ||/== 2u ||/
 * @mutant s/0x0Du ?/0x0Eu ?/
 * @mutant s/== 0x0Cu/== 0x0Bu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_colour_kept((uint8_t)in->d[0]) == (ref->end.d[0] & 0xFFu);
}

SOR1_PARITY_ENTRY(0x010F6Au, call, "sor1_colour_kept", 0u)
