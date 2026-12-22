/*
 * $008454 sor1_patterns_add: the list D0. No result.
 *
 * @sweep FFDCD0 0 0 --set8 FFDCD1 01 --set8 FFDCD7 01 --set8 FFDCDD 00 --set8 FFDCDC 00 --set8 FFDCDE 00 --set8 FFDCDF 00
 * @mutant s/while (sor1_r32(to) != 0u)/if (sor1_r32(to) != 0u)/
 * @mutant s/i <= last/i < last/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_patterns_add((uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x008454u, call, "sor1_patterns_add", 0u)
