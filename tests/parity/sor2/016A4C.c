/*
 * $016A4C sor2_signal_throw: Signal in A2, from its state table
 * (the pass reads nothing it leaves); work RAM is compared.
 *
 * @every 1
 * @mutant s/OBJ_GUARD, 0x1Eu/OBJ_GUARD, 0x1Fu/
 * @mutant s/OBJ_ANIM) ^ 1u/OBJ_ANIM) ^ 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_signal_throw(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x016A4Cu, call, "sor2_signal_throw", 2u)
