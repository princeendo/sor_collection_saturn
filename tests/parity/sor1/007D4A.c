/*
 * $007D4A sor1_object_7d4a: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD901 00 --setreg A0 FFFFD900
 * @mutant / sor1_object_7d4a(/,/^}/s/case 0u: still_7d56(object); break;/case 0u: break;/
 * @mutant s/0x18u);$/0x10u);/
 * @mutant s/0x3B0u, 0xF0u, 0u/0x3B0u, 0xF0u, 1u/
 * @mutant s/0x3B0u, 0xF0u/0x3B1u, 0xF1u/
 * @mutant s/0x06E7EAu/0x06E822u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_7d4a(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007D4Au, call, "sor1_object_7d4a", 0u)
