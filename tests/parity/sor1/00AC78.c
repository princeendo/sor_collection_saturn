/*
 * $00AC78 sor1_spans_meet: the places D0 and D1, the sizes A2 and A3; D7 is the answer.
 *
 * @sweep FFFF00 0 0  --setreg D0 100 --setreg D1 100 --setreg A2 1A693 --setreg A3 1ABAD
 * @sweep FFFF00 0 0  --setreg D0 100 --setreg D1 109 --setreg A2 1A693 --setreg A3 1ABAD
 * @sweep FFFF00 0 0  --setreg D0 100 --setreg D1 10A --setreg A2 1A693 --setreg A3 1ABAD
 * @sweep FFFF00 0 0  --setreg D0 100 --setreg D1 EA --setreg A2 1A693 --setreg A3 1ABAD
 * @sweep FFFF00 0 0  --setreg D0 100 --setreg D1 E9 --setreg A2 1A693 --setreg A3 1ABAD
 * @sweep FFFF00 0 0  --setreg D0 5 --setreg D1 FFFF --setreg A2 1A693 --setreg A3 1ABAD
 * @sweep FFFF00 0 0  --setreg D0 FFEC --setreg D1 FFEC --setreg A2 1A693 --setreg A3 1ABAD
 * @mutant s/b_from <= a_to/b_from < a_to/
 * @mutant s/b_to >= a_from/b_to > a_from/
 * @mutant s/(int32_t)(int8_t)sa\[0\]/(int32_t)sa[0]/
 * @mutant s/b_from + (uint32_t)(int32_t)(int8_t)sb\[1\]/b_from + sb[0]/
 * @mutant s/b_from <= a_to/(uint16_t)b_from <= (uint16_t)a_to/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_spans_meet((uint16_t)in->d[0], in->a[2], (uint16_t)in->d[1], in->a[3]) == (ref->end.d[7] != 0u);
}

SOR1_PARITY_ENTRY(0x00AC78u, call, "sor1_spans_meet", 0u)
