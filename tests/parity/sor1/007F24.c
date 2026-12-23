/*
 * $007F24 sor1_vram_e000_clear: no argument, no result.
 *
 * @mutant s/0x60000003u/0x50000003u/
 * @mutant s/sor1_vdp_fill(0u)/sor1_vdp_fill(1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_vram_e000_clear();
    return true;
}

SOR1_PARITY_ENTRY(0x007F24u, call, "sor1_vram_e000_clear", 0u)
