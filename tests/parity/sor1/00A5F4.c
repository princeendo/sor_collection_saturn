/*
 * $00A5F4 sor1_tilemaps: the list D0. No result.
 *
 * @sweep FFFF00 0 0  --setreg D0 7080006
 * @sweep FFFF00 0 0  --setreg D0 0
 * @mutant s/i < 4u; i++, list/i < 3u; i++, list/
 * @mutant s/list >>= 8/list >>= 4/
 * @mutant s/0x00A612u/0x00A616u/
 * @mutant s/if (map != 0u)/if (map > 6u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_tilemaps(in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00A5F4u, call, "sor1_tilemaps", 0u)
