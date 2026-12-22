/*
 * $003936 sor1_state_flags: the object A0. No result.
 *
 * @sweep FFB858 0 0 --set8 FFB858 FF --set8 FFB8D8 FF
 * @mutant s/0x00394Eu/0x00394Fu/
 * @mutant s/0x51u, 1u/0x51u, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_flags(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x003936u, call, "sor1_state_flags", 0u)
