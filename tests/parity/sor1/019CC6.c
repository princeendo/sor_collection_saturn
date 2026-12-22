/*
 * $019CC6 sor1_strips_start: the plane A1. No result.
 *
 * @mutant s/2Eu) - 1u/2Eu) - 2u/
 * @mutant s/0x44u) + 1u/0x44u)/
 * @mutant s/strip + 0x0Cu, (uint16_t)its/strip + 0x0Cu, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_strips_start(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x019CC6u, call, "sor1_strips_start", 0u)
