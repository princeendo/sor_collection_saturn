/*
 * $015604 sor1_thrown_speed: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB809 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB809 02 --setreg A0 FFD900
 * @mutant s/left ? 0u - 0x3000u/!left ? 0u - 0x3000u/
 * @mutant s/left ? 0u - 0x38000u/!left ? 0u - 0x38000u/
 * @mutant s/0xFFF80000u/0xFFF70000u/
 * @mutant s/: 0x3000u/: 0x4000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_thrown_speed(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x015604u, call, "sor1_thrown_speed", 0u)
