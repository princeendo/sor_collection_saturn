/*
 * $02383A sor2_div_fixed: D4.W / D5.W as 16.16 in D4. Its callers
 * ($023878, $0238C8, both with D5 = 8) read D4 alone, which is compared.
 *
 * @every 1
 * @sweep FFFC22 0 0 --setreg D5 0
 * @sweep FFFC22 0 0 --setreg D5 3
 * @sweep FFFC22 0 0 --setreg D5 7 --setreg D4 1C
 * @sweep FFFC22 0 0 --setreg D5 FFFF --setreg D4 FFFF
 * @mutant s/if (den == 0u) return num;/if (den == 0u) return 0u;/
 * @mutant s/if (r == 0u) return q << 16;/if (r == 0u) return q;/
 * @mutant s/(r << 16) \/ den/(r << 15) \/ den/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_div_fixed((uint16_t)in->d[4], (uint16_t)in->d[5]) == ref->end.d[4];
}

SOR2_PARITY_ENTRY(0x02383Au, call, "sor2_div_fixed", 0u)
