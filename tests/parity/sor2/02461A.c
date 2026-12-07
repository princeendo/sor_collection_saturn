/*
 * $02461A sor2_ending_font_tile: the character code in D0.W. Its caller
 * ($024672) reads the D0.W it returns, which is compared.
 *
 * @from 131650
 * @every 4
 * @sweep FFFC22 0 0 --setreg D0 1
 * @mutant s/if (c == 1u) return 8u;//
 * @mutant s/(c - 0xB1u) \* 4u + 0x0Cu/(c - 0xB0u) * 4u + 0x0Cu/
 * @mutant s/\* 4u + 0x0Cu/\* 4u + 0x0Du/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_ending_font_tile((uint16_t)in->d[0]) == (uint16_t)ref->end.d[0];
}

SOR2_PARITY_ENTRY(0x02461Au, call, "sor2_ending_font_tile", 0u)
