/*
 * $000E46 sor1_enemy_free: the object A1, and Z set when one is free.
 *
 * @sweep FFB900 0 0 --set8 FFB900 01
 * @mutant s/find(1u, 0u/find(2u, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    uint32_t object;
    const bool found = sor1_enemy_free(&object);
    return (object & 0xFFFFFFu) == (ref->end.a[1] & 0xFFFFFFu) && found == ((ref->end.sr & 4u) != 0u);
}

SOR1_PARITY_ENTRY(0x000E46u, call, "sor1_enemy_free", 0u)
