/*
 * $01D276 sor2_twin_rise: the enemy in A2, D3.B. Work RAM and D3.B (handed
 * on, +$DE bit 4 is always set) are compared.
 *
 * @every 1
 * @from 72400
 * @sweep D2 0 1
 * @sweep CE 0 1
 * @mutant s/t.dx > 0x0060u/t.dx > 0x005Fu/
 * @mutant s/0x0032u/0x0031u/
 * @mutant s/- 0x00100000u/- 0x00080000u/
 * @mutant s/0x0048u/0x0046u/
 * @mutant s/OBJ_FLAGS_DE) | 0x10u)/OBJ_FLAGS_DE) | 0x20u)/
 * @mutant s/d3 = sor2_target_d3(t);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_twin_rise(in->a[2], (uint8_t)in->d[3]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x01D276u, call, "sor2_twin_rise", 2u)
