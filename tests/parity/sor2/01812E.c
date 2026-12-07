/*
 * $01812E sor2_kind22_slide: the enemy in A2 and the pass's D3.B, from
 * kind $22's state table (the pass reads nothing it leaves); work RAM is
 * compared.
 *
 * @from 121060
 * @every 1
 * @unreplayable
 * @sweep 4A 0 0 --set8 4A 00 --set8 1E 00 --set8 18 00 --set8 19 02
 * @sweep 4A 0 0 --set8 4A 00 --set8 1E 00 --set8 18 00 --set8 19 02 --set8 2A 00 --set8 2B 00 --set8 2C 00 --set8 2D 01 --set8 2E 00 --set8 2F 00 --set8 30 10 --set8 31 00
 * @mutant s/(wait - 1u)/(wait - 2u)/
 * @mutant s/OBJ_FRAME) != 2u/OBJ_FRAME) != 3u/
 * @mutant s/(left \& 0x80000000u) != 0u/left == 0u/
 * @mutant s/OBJ_ANIM_LO) \& 1u) == 0u) sor2_w32/OBJ_ANIM_LO) \& 1u) != 0u) sor2_w32/
 * @mutant s/slide - sor2_r32/slide + sor2_r32/
 * @mutant s/sor2_w32(self + OBJ_SLIDE_DROP, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_slide(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01812Eu, call, "sor2_kind22_slide", 2u)
