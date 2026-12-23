/*
 * $0190E0 sor1_bands_scroll_own: the plane A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 23 --set8 FFE102 02 --set8 FFE103 34
 * @sweep FFFF00 0 0 --set8 FFE002 05 --set8 FFE003 23 --set8 FFE102 06 --set8 FFE103 34
 * @mutant s/plane, 0xFF5000u/plane, 0xFF5200u/
 * @mutant s/sor1_r16(plane + 2u)); }/sor1_r16(plane)); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_bands_scroll_own(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x0190E0u, call, "sor1_bands_scroll_own", 0u)
