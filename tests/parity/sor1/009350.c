/*
 * $009350 sor1_not_enemy: the type D0.B; Z clear when it is none.
 *
 * @sweep FFFF00 0 0  --setreg D0 1F
 * @sweep FFFF00 0 0  --setreg D0 20
 * @sweep FFFF00 0 0  --setreg D0 21
 * @sweep FFFF00 0 0  --setreg D0 22
 * @sweep FFFF00 0 0  --setreg D0 23
 * @sweep FFFF00 0 0  --setreg D0 24
 * @sweep FFFF00 0 0  --setreg D0 25
 * @sweep FFFF00 0 0  --setreg D0 26
 * @sweep FFFF00 0 0  --setreg D0 27
 * @sweep FFFF00 0 0  --setreg D0 28
 * @sweep FFFF00 0 0  --setreg D0 29
 * @sweep FFFF00 0 0  --setreg D0 2A
 * @sweep FFFF00 0 0  --setreg D0 2B
 * @sweep FFFF00 0 0  --setreg D0 2C
 * @sweep FFFF00 0 0  --setreg D0 0
 * @sweep FFFF00 0 0  --setreg D0 9F
 * @sweep FFFF00 0 0  --setreg D0 A0
 * @sweep FFFF00 0 0  --setreg D0 FF
 * @mutant s/kind >= 0x0Bu/kind >= 0x0Au/
 * @mutant s/kind >= 0x0Bu/kind >= 0x0Cu/
 * @mutant s/(type - 0x20u)/(type - 0x21u)/
 * @mutant s/kind >= 0x0Bu || //
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_not_enemy((uint8_t)in->d[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x009350u, call, "sor1_not_enemy", 0u)
