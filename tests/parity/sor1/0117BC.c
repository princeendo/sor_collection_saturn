/*
 * $0117BC sor1_player_label: the player A0. No result.
 *
 * @sweep FFFF00 0 0  --setreg A0 FFFFB800
 * @sweep FFFF00 0 0  --setreg A0 FFFFB880
 * @mutant s/0x0117ECu : 0x0117F4u/0x0117F4u : 0x0117F4u/
 * @mutant s/0u : 0x34u/0u : 0x36u/
 * @mutant s/i <= sor1_be16(text)/i < sor1_be16(text)/
 * @mutant s/0xB800u; }/0xB880u; }/
 * @mutant s/+ text\[4u + i\]/+ text[3u + i]/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_player_label(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0117BCu, call, "sor1_player_label", 0u)
