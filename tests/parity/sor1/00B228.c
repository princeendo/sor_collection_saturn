/*
 * $00B228 sor1_stop: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --setreg A0 FFFFB900 --set8 FFB924 12 --set8 FFB925 34 --set8 FFB926 56 --set8 FFB927 78
 * @mutant s/i < 12u; i += 4u) sor1_w32(object + 0x1Cu/i < 8u; i += 4u) sor1_w32(object + 0x1Cu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_stop(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B228u, call, "sor1_stop", 0u)
