/*
 * $00B1DE sor1_state_next_4: the object A0, the animations A1, the tile D1. No result.
 *
 * @sweep FFFF00 0 0  --setreg A1 0003468A --setreg D1 A5B6
 * @sweep FFFF00 0 0 --set8 FFD930 41 --setreg A0 FFFFD900
 * @mutant s/s, 4u, t/s, 5u, t/
 * @mutant s/animations, 4u, tile/animations, 4u, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_next_4(in->a[0], in->a[1], (uint16_t)in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B1DEu, call, "sor1_state_next_4", 0u)
