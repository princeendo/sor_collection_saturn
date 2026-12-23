/*
 * $000FE2 sor1_state_next_0_fe2: the object A0, the animations A1, the tile D1. No result.
 *
 * @sweep FFFF00 0 0  --setreg A1 0003468A --setreg D1 A5B6
 * @sweep FFFF00 0 0 --set8 FFD930 41 --setreg A0 FFFFD900
 * @mutant s/{ sor1_state_next_0(object, animations, tile); }/{ sor1_state_next_0(object, animations, (uint16_t)(tile + 1u)); }/
 * @mutant s/{ sor1_state_next_0(object, animations, tile); }/{ sor1_state_next_2(object, animations, tile); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_next_0_fe2(in->a[0], in->a[1], (uint16_t)in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x000FE2u, call, "sor1_state_next_0_fe2", 0u)
