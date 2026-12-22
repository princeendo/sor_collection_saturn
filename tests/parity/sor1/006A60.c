/*
 * $006A60 sor1_pickup_sound: no argument, no result.
 *
 * @mutant s/0xC7u/0xC8u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_pickup_sound();
    return true;
}

SOR1_PARITY_ENTRY(0x006A60u, call, "sor1_pickup_sound", 0u)
