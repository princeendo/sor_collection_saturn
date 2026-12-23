/*
 * $007F18 sor1_vram_c000_clear: no argument, no result.
 *
 * @mutant s/0x40000003u/0x60000003u/
 * @mutant s/i < 32u/i < 31u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_vram_c000_clear();
    return true;
}

SOR1_PARITY_ENTRY(0x007F18u, call, "sor1_vram_c000_clear", 0u)
