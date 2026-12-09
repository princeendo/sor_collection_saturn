/*
 * $019924 sor2_kind30_lurk_d3: the object in A2, D3.B. Its dispatcher
 * hands the D3.B it leaves to the next handler with +$DE bit 4 set; work
 * RAM and D3.B are compared.
 *
 * @from 68500
 * @every 1
 * @sweep FFFC22 -160 160 --step 8 --setreg D3 5A --max 16
 * @mutant s/t.dx > 0x50u)/t.dx > 0x40u)/
 * @mutant s/set_anim(self, 0x1Eu);/set_anim(self, 0x1Cu);/
 * @mutant s/or8(self + OBJ_FLAGS_DE, 0x10u);/or8(self + OBJ_FLAGS_DE, 0x20u);/
 * @mutant s/d3 = sor2_target_d3(t);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind30_lurk_d3(in->a[2], (uint8_t)in->d[3]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x019924u, call, "sor2_kind30_lurk_d3", 2u)
