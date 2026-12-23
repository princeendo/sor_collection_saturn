/*
 * $00733A sor1_wait_state_8: the object A0. No result. No route reaches the state: captured at a sibling.
 *
 * @capture-at $0072E2
 * @sweep FFFF00 0 0 --set8 FFD950 01 --set8 FFD901 00 --set8 FFD930 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD950 02 --set8 FFD901 00 --set8 FFD930 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD950 00 --set8 FFD901 00 --set8 FFD930 07 --setreg A0 FFFFD900
 * @mutant s/left == 0u/left != 0u/
 * @mutant s/object, 8u/object, 9u/
 * @mutant s/0x00018000u/0x00010000u/
 * @mutant s/0x50u) - 1u/0x50u) - 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_wait_state_8(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00733Au, call, "sor1_wait_state_8", 0u)
