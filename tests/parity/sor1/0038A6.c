/*
 * $0038A6 sor1_gravity_weak: the object A0. No result.
 *
 * @mutant s/0x3800u/0x3900u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_gravity_weak(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0038A6u, call, "sor1_gravity_weak", 0u)
