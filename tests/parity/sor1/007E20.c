/*
 * $007E20 sor1_object_7e20: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD960 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD960 02 --setreg A0 FFFFD900
 * @mutant / sor1_object_7e20(/,/^}/s/case 0u: eight_start(object); break;/case 0u: eight_wait(object); break;/
 * @mutant / sor1_object_7e20(/,/^}/s/case 1u: eight_wait(object); break;/case 1u: eight_start(object); break;/
 * @mutant s/0x60u, 8u/0x60u, 9u/
 * @mutant s/0xFFFA0Du, 1u/0xFFFA0Du, 2u/
 * @mutant s/^    bits_set(object, 1u);$/    ;/
 * @mutant s/0x06E84Cu/0x06E822u/
 * @mutant s/if (!count8(object + 0x60u)) return;/if (count8(object + 0x60u)) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_7e20(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007E20u, call, "sor1_object_7e20", 0u)
