/*
 * $00A82A sor1_enigma_maps: the list D0. No result.
 *
 * @sweep FFFF00 0 0  --setreg D0 06040201
 * @sweep FFFF00 0 0  --setreg D0 00000502
 * @mutant s/t >>= 8)/t >> 8)/
 * @mutant s/ap == 0u/ap != 0u/
 * @mutant s/ & 0xFFu;/ \& 0x100u;/
 * @mutant s/ap == 0u) cont/ap == 1u) cont/
 * @mutant s/ta(0x00A850u + /ta(0xA851u + /
 * @mutant s/ \* 10u, 1/ * 11u, 1/
 * @mutant s/50u + map/50u - map/
 * @mutant s/try + 4),/try - 4),/
 * @mutant s/try + 8))/try - 8))/
 * @mutant s/^        sor1_enigma_map(sor1_be32(entry + 4), sor1_be32(entry), sor1_be16(entry + 8));$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_enigma_maps(in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00A82Au, call, "sor1_enigma_maps", 0u)
