/*
 * $00A8B8 sor1_byte_maps: the list D0. No result.
 *
 * @sweep FFFF00 0 0 --setreg D0 0
 * @sweep FFFF00 0 0 --setreg D0 2000100
 * @mutant s/i < 4u; i++, list/i < 3u; i++, list/
 * @mutant s/list >>= 8/list >>= 4/
 * @mutant s/if (block != 0u) sor1/if (block > 1u) sor1/
 * @mutant s/0x00A8D6u/0x00A8DAu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_byte_maps(in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00A8B8u, call, "sor1_byte_maps", 0u)
