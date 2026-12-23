/*
 * $00A63A sor1_tiles_unpack: the list D0. No result. The Nemesis code table is left out (D-141).
 *
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --setreg D0 0
 * @sweep FFFF00 0 0 --setreg D0 1000200
 * @mutant s/i < 4u; i++, list/i < 3u; i++, list/
 * @mutant s/list >>= 8/list >>= 4/
 * @mutant s/if (set == 0u) continue;//
 * @mutant s/0x00A65Au/0x00A662u/
 * @mutant s/sor1_be32(entry), 4u/sor1_be32(entry + 4), 4u/
 * @mutant s/sor1_nemesis_vdp(sor1_be32(entry + 4))/sor1_nemesis_vdp(sor1_be32(sor1_data(0x00A666u, 4u)))/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_tiles_unpack(in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00A63Au, call, "sor1_tiles_unpack", 0u)
