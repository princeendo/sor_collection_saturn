/*
 * $018EDE sor2_kind56_nudge_first: the object in A2, the caller's D5 (bit
 * 0: facing). Its callers read A0 alone (compared); work RAM is compared.
 *
 * @from 17000
 * @every 1
 * @sweep FFFC22 0 0 --setreg D5 0
 * @sweep FFFC22 0 0 --setreg D5 1
 * @mutant s/return sor2_part_nudge_b(sor2_r8(a + OBJ_SLOT), facing);/return sor2_part_nudge_b(sor2_r8(self + OBJ_SLOT), facing);/
 * @mutant s/const uint32_t a = sor2_part_nudge_a(sor2_r8(self + OBJ_SLOT), facing);/const uint32_t a = sor2_part_nudge_c(sor2_r8(self + OBJ_SLOT), facing);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind56_nudge_first(in->a[2], in->d[5]) == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x018EDEu, call, "sor2_kind56_nudge_first", 2u)
