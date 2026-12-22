/*
 * $00389A sor1_gravity: the object A0. No result.
 *
 * @mutant s/0xE800u/0xE000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_gravity(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00389Au, call, "sor1_gravity", 0u)
