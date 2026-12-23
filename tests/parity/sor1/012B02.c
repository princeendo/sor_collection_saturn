/*
 * $012B02 sor1_object_clear_12b02: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 01 --set8 FFD940 33 --set8 FFD97F 44 --set8 FFD980 55 --setreg A0 FFFFD900
 * @mutant s/fill128(object, 0u)/fill128(object, 1u)/
 * @mutant s/fill128(object, 0u)/fill128(object + 4u, 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_clear_12b02(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x012B02u, call, "sor1_object_clear_12b02", 0u)
