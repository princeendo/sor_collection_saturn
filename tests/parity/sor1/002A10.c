/*
 * $002A10 sor1_state_gravity_2a10: the player A0. No result.
 *
 * @mutant s/sor1_gravity(player); }/(void)player; }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_gravity_2a10(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002A10u, call, "sor1_state_gravity_2a10", 0u)
