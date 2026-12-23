/*
 * $007F00 sor1_vram_planes_clear: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFDA00 12 --set8 FFDA01 34 --set8 FFDA02 56 --set8 FFDA03 78
 * @mutant s/^    sor1_vram_c000_clear();//
 * @mutant s/^    sor1_vram_d000_clear();//
 * @mutant s/0x70000003u/0x40000003u/
 * @mutant s/VDP_DATA, 0u, 4u/VDP_DATA, 0u, 2u/
 * @mutant s/0xFFDA00u, 0u/0xFFDA00u, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_vram_planes_clear();
    return true;
}

SOR1_PARITY_ENTRY(0x007F00u, call, "sor1_vram_planes_clear", 0u)
