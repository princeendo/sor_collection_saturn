/*
 * $0171F8 sor1_object_clear: the object A2. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB97C 01 --set8 FFB97D 02 --set8 FFB97E 03 --set8 FFB97F 04 --set8 FFB980 05 --setreg A2 FFFFB900
 * @mutant s/i < 0x80u/i < 0x7Cu/
 * @mutant s/i < 0x80u/i < 0x84u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_clear(in->a[2]);
    return true;
}

SOR1_PARITY_ENTRY(0x0171F8u, call, "sor1_object_clear", 0u)
