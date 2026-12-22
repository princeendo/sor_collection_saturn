/*
 * $03F284 sor1_vdp_story: no arguments, no result.
 *
 * @mutant s/0x8D2Fu/0x8D2Eu/
 * @mutant s/i < 4u; i++/i < 3u; i++/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor1_vdp_story();
    return true;
}

SOR1_PARITY_ENTRY(0x03F284u, call, "sor1_vdp_story", 0u)
