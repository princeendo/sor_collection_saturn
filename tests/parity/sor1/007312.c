/*
 * $007312 sor1_to_depth_30: the object A0. No result. No route runs it: captured at $0072E2.
 *
 * @capture-at 0072E2
 * @sweep FFFF00 0 0  --set8 14 00 --set8 15 30 --set8 16 00 --set8 17 00 --set8 20 FF --set8 21 FF --set8 22 F0 --set8 23 00 --set8 24 00 --set8 25 01 --set8 26 00 --set8 27 00 --set8 1C 00 --set8 1D 02 --set8 1E 00 --set8 1F 00 --set8 30 05 --set8 50 00 --set8 1 FF
 * @sweep FFFF00 0 0  --set8 14 00 --set8 15 31 --set8 16 00 --set8 17 00 --set8 20 FF --set8 21 FE --set8 22 F0 --set8 23 00 --set8 24 00 --set8 25 01 --set8 26 00 --set8 27 00 --set8 1C 00 --set8 1D 02 --set8 1E 00 --set8 1F 00 --set8 30 05 --set8 50 00 --set8 1 FF
 * @sweep FFFF00 0 0  --set8 14 00 --set8 15 30 --set8 16 00 --set8 17 00 --set8 20 FF --set8 21 FE --set8 22 F0 --set8 23 00 --set8 24 00 --set8 25 01 --set8 26 00 --set8 27 00 --set8 1C 00 --set8 1D 02 --set8 1E 00 --set8 1F 00 --set8 30 05 --set8 50 00 --set8 1 FF
 * @sweep FFFF00 0 0  --set8 14 00 --set8 15 20 --set8 16 00 --set8 17 00 --set8 20 FF --set8 21 FF --set8 22 00 --set8 23 00 --set8 24 00 --set8 25 01 --set8 26 00 --set8 27 00 --set8 1C 00 --set8 1D 02 --set8 1E 00 --set8 1F 00 --set8 30 05 --set8 50 00 --set8 1 FF
 * @mutant s/0x20u) + 0x1000u/0x20u) + 0x2000u/
 * @mutant s/^    sor1_move(object);$/    (void)object;/
 * @mutant s/>= 0x30u) return/> 0x30u) return/
 * @mutant s/>= 0x30u) return/>= 0x2Fu) return/
 * @mutant s/0x30u, 7u/0x30u, 6u/
 * @mutant s/0x50u, 0x0Au/0x50u, 0x0Bu/
 * @mutant s/object + 1u) \& 0xFBu/object + 1u) \& 0xFFu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_to_depth_30(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007312u, call, "sor1_to_depth_30", 0u)
