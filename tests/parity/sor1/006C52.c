/*
 * $006C52 sor1_state_4_after: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD947 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD947 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD947 00 --setreg A0 FFFFD900
 * @mutant s/left : 8u/left : 7u/
 * @mutant s/0x30u, 4u/0x30u, 5u/
 * @mutant s/if (left == 0u) sor1/sor1/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_4_after(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006C52u, call, "sor1_state_4_after", 0u)
