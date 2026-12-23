/*
 * $007356 sor1_to_depth_58: the object A0. No result. No route runs it: captured at $0072E2.
 *
 * @capture-at 0072E2
 * @sweep FFFF00 0 0  --set8 14 00 --set8 15 57 --set8 16 00 --set8 17 00 --set8 20 00 --set8 21 01 --set8 22 00 --set8 23 00 --set8 24 00 --set8 25 01 --set8 26 00 --set8 27 00 --set8 1C 00 --set8 1D 02 --set8 1E 00 --set8 1F 00 --set8 30 05 --set8 50 00 --set8 1 FF
 * @sweep FFFF00 0 0  --set8 14 00 --set8 15 56 --set8 16 00 --set8 17 00 --set8 20 00 --set8 21 01 --set8 22 00 --set8 23 00 --set8 24 00 --set8 25 01 --set8 26 00 --set8 27 00 --set8 1C 00 --set8 1D 02 --set8 1E 00 --set8 1F 00 --set8 30 05 --set8 50 00 --set8 1 FF
 * @sweep FFFF00 0 0  --set8 14 00 --set8 15 60 --set8 16 00 --set8 17 00 --set8 20 00 --set8 21 00 --set8 22 00 --set8 23 00 --set8 24 00 --set8 25 01 --set8 26 00 --set8 27 00 --set8 1C 00 --set8 1D 02 --set8 1E 00 --set8 1F 00 --set8 30 05 --set8 50 00 --set8 1 FF
 * @mutant s/^    sor1_move(object);$/    (void)object;/
 * @mutant s/< 0x58u) return/<= 0x58u) return/
 * @mutant s/< 0x58u) return/< 0x57u) return/
 * @mutant s/0x30u, 4u/0x30u, 3u/
 * @mutant s/object + 1u) \& 0xFBu/object + 1u) \& 0xFFu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_to_depth_58(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007356u, call, "sor1_to_depth_58", 0u)
