/*
 * $0072F4 sor1_wait_state_6: the object A0. No result. No route reaches the state: captured at a sibling.
 *
 * @capture-at $0072E2
 * @sweep FFFF00 0 0 --set8 FFFB1A 00 --set8 FFFB1B 01 --set8 FFD901 00 --set8 FFD930 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFB1A 00 --set8 FFFB1B 00 --set8 FFD901 00 --set8 FFD930 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFB1A 00 --set8 FFFB1B 02 --set8 FFD901 00 --set8 FFD930 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFB1A 01 --set8 FFFB1B 01 --set8 FFD901 00 --set8 FFD930 04 --setreg A0 FFFFD900
 * @mutant s/(0xFFFB1Au) == 1u/(0xFFFB1Au) >= 1u/
 * @mutant s/object, 6u/object, 7u/
 * @mutant s/0xFFFC0000u/0xFFFD0000u/
 * @mutant s/ | 4u);/ | 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_wait_state_6(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0072F4u, call, "sor1_wait_state_6", 0u)
