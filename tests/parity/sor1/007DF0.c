/*
 * $007DF0 sor1_object_7df0: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD901 00 --setreg A0 FFFFD900
 * @mutant / sor1_object_7df0(/,/^}/s/case 0u: still_7dfc(object); break;/case 0u: break;/
 * @mutant s/bits_set(object, 8u)/bits_set(object, 9u)/
 * @mutant s/0x300u, 1u, 0xA0u/0x300u, 0u, 0xA0u/
 * @mutant s/0x06E84Cu/0x06E822u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_7df0(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007DF0u, call, "sor1_object_7df0", 0u)
