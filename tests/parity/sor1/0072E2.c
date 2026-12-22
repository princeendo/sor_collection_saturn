/*
 * $0072E2 sor1_wait_state_3: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD950 01 --set8 FFD930 05 --set8 FFD931 05 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD950 02 --set8 FFD930 05 --set8 FFD931 05 --setreg A0 FFD900
 * @mutant s/left == 0u) sor1_w16(object + 0x30u, 0x0300u/left == 1u) sor1_w16(object + 0x30u, 0x0300u/
 * @mutant s/0x30u, 0x0300u/0x30u, 0x0305u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_wait_state_3(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0072E2u, call, "sor1_wait_state_3", 0u)
