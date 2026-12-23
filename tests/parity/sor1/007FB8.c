/*
 * $007FB8 sor1_vdp_clear: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFE000 11 --set8 FFE1FF 22 --set8 FFE200 33 --set8 FFF400 11 --set8 FFF4FF 22 --set8 FFF500 33 --set8 FFDA00 44 --setreg A0 FFFFD900
 * @mutant s/i < 16u/i < 15u/
 * @mutant s/0x93FF94FFu/0x93FF94FEu/
 * @mutant s/0x40000080u/0x40000000u/
 * @mutant s/ \& 2u) != 0u) { }/ \& 1u) != 0u) { }/
 * @mutant s/0x96FAu/0x96FBu/
 * @mutant s/^    sor1_planes_data_clear();/    ;/
 * @mutant s/^    sor1_palettes_clear();/    ;/
 * @mutant s/^    sor1_vdp_registers();/    ;/
 * @mutant s/0xFFDA00u, 0u/0xFFDA00u, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_vdp_clear();
    return true;
}

SOR1_PARITY_ENTRY(0x007FB8u, call, "sor1_vdp_clear", 0u)
