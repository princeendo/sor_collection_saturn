/*
 * $006862 sor1_short_lived: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD950 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD950 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD90D 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD90D 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD90D 00 --setreg A0 FFFFD900
 * @mutant / sor1_short_lived(/,/^}/s/case 0u: short_lived_start(object); break;/case 0u: frame_time_end(object); break;/
 * @mutant / sor1_short_lived(/,/^}/s/case 1u: frame_time_end(object); break;/case 1u: short_lived_start(object); break;/
 * @mutant s/0x06F0A2u/0x06F0CCu/
 * @mutant s/0x0Au, 1u);$/0x0Au, 2u);/
 * @mutant s/if (sor1_r8(object + 0x50u) != 0u) sor1_w8(object + 0x0Au/if (sor1_r8(object + 0x50u) == 0u) sor1_w8(object + 0x0Au/
 * @mutant s/if (count8(object + 0x0Du)) sor1_object_end/if (!count8(object + 0x0Du)) sor1_object_end/
 * @mutant s/(uint8_t)(sor1_r8(at) - 1u)/(uint8_t)(sor1_r8(at) - 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_short_lived(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006862u, call, "sor1_short_lived", 0u)
