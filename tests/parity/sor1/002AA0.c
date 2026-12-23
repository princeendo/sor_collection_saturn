/*
 * $002AA0 sor1_state_gravity_slow_fall: a jump to $0038AE: the player A0. No result.
 *
 * @mutant s/{ sor1_gravity_slow_fall(player); }/{ (void)player; }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_gravity_slow_fall(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002AA0u, call, "sor1_state_gravity_slow_fall", 0u)
