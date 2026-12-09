/*
 * $00E63E sor2_enemy_wait_wake_d3: the enemy in A2, D3.B. Its dispatcher
 * hands the D3.B it leaves to the next handler when no area move follows
 * (+$DE bit 4); work RAM and D3.B are compared.
 *
 * @every 29
 * @sweep 20 40 72 --step 4 --set8 20 00 --set8 21 00 --set8 FFFC22 00 --set8 FFFC23 00
 * @sweep 20 -128 128 --step 8 --set8 FFFC22 04 --set8 FFFC23 00 --set8 FFFC26 04 --set8 FFFC27 00
 * @mutant s/>= 0x30)/>= 0x40)/
 * @mutant s/t.dx > 0x70u/t.dx > 0x60u/
 * @mutant s/sor2_w16(self + OBJ_D0, 0x14u);/sor2_w16(self + OBJ_D0, 0x15u);/
 * @mutant s/or8(self + OBJ_DE, 0x10u);/or8(self + OBJ_DE, 0x20u);/
 * @mutant s/d3 = sor2_target_d3(t);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_enemy_wait_wake_d3(in->a[2], (uint8_t)in->d[3]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x00E63Eu, call, "sor2_enemy_wait_wake_d3", 2u)
