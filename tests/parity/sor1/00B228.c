/*
 * $00B228 sor1_stop: the object A0. No result.
 *
 * @mutant s/i < 12u; i += 4u) sor1_w32(object + 0x1Cu/i < 8u; i += 4u) sor1_w32(object + 0x1Cu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_stop(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B228u, call, "sor1_stop", 0u)
