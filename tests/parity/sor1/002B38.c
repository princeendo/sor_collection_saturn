/*
 * $002B38 sor1_state_fall: the player A0. No result.
 *
 * @mutant s/{ sor1_gravity(player); }/{ (void)player; }/
 * @mutant s/sor1_gravity(player)/sor1_gravity_slow_fall(player)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_fall(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002B38u, call, "sor1_state_fall", 0u)
