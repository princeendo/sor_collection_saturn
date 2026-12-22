/*
 * $00B7F8 sor1_planes_clear: no argument, no result.
 *
 * @mutant s/0x40000003u/0x60000003u/
 * @mutant s/i < 128u/i < 127u/
 * @mutant s/vdp_fill(0u)/vdp_fill(1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_planes_clear();
    return true;
}

SOR1_PARITY_ENTRY(0x00B7F8u, call, "sor1_planes_clear", 0u)
