/*
 * $017924 sor1_speed_60_2: the object A0. No result.
 *
 * @sweep FFFF00 0 0  --set8 60 00
 * @sweep FFFF00 0 0  --set8 60 01
 * @mutant s/sor1_speed_60(object, 2u)/sor1_speed_60(object, 4u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_speed_60_2(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x017924u, call, "sor1_speed_60_2", 0u)
