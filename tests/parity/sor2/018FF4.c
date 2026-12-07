/*
 * $018FF4 sor2_part_nudge_b: the index in D0.B, the caller's D5 (bit 0:
 * facing). Its callers read A0 alone (compared); work RAM is compared.
 *
 * @every 1
 * @from 17000
 * @sweep FFFC22 0 0 --setreg D5 0
 * @sweep FFFC22 0 0 --setreg D5 1
 * @mutant s/if ((facing \& 1u) != 0u)/if ((facing \& 2u) != 0u)/
 * @mutant s/<< 5);/<< 4);/
 * @mutant s/0x00020000u, 0xFFFD0000u)/0x00020000u, 0xFFFE0000u)/
 * @mutant s/sor2_r32(slot + OBJ_Y) + dy/sor2_r32(slot + OBJ_Y) - dy/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_part_nudge_b((uint8_t)in->d[0], in->d[5]) == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x018FF4u, call, "sor2_part_nudge_b", 0u)
