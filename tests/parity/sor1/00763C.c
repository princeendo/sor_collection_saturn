/*
 * $00763C sor1_flag_1_7: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD901 05 --setreg A0 FFD900
 * @mutant s/| 0x80u/| 0x40u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_flag_1_7(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00763Cu, call, "sor1_flag_1_7", 0u)
