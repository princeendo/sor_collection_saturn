/*
 * $0082D2 sor1_enigma_map: the map A0 to work RAM at A1, D0 added. No result.
 *
 * @sweep FFFF00 0 0 --setreg D0 4321
 * @mutant s/sor1_be32(head + 4)/sor1_be32(head)/
 * @mutant s/sor1_w32(dst, sor1_be32(head))/sor1_w32(dst, 0u)/
 * @mutant s/src + 8u, dst + 8u, add/src + 8u, dst + 8u, 0u/
 * @mutant s/src + 8u, dst + 8u, add/src + 8u, dst + 6u, add/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_enigma_map(in->a[0], in->a[1], (uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0082D2u, call, "sor1_enigma_map", 0u)
