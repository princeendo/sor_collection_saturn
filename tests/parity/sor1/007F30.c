/*
 * $007F30 sor1_vram_d000_clear: no argument, no result.
 *
 * @mutant s/0x50000003u/0x40000003u/
 * @mutant s/i < 32u; i++) sor1_vdp_fill/i < 31u; i++) sor1_vdp_fill/
 * @mutant s/fill(0u)/fill(1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_vram_d000_clear();
    return true;
}

SOR1_PARITY_ENTRY(0x007F30u, call, "sor1_vram_d000_clear", 0u)
