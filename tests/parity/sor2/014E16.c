/*
 * $014E16 sor2_barbon_start_d3: the enemy in A2, D3.B, from the enemy
 * dispatcher ($00DDE6, table $014DB2 state $14), which hands the D3.B it
 * leaves to the next handler with +$DE bit 4 set. Work RAM and D3.B are
 * compared, D3.B except for +$CE 1: $015458's D3 is not modelled (it
 * sets no +$DE bit 4, so the area move overwrites D3).
 *
 * +$CE = 1 waits at the bar ($015458), whose break-out sound $0211
 * reads the Z80 bus in the driver; those captures replay and are
 * compared since 2026-12-07.
 *
 * @every 1
 * @sweep CE 0 5 --set8 CE 00 --set8 CF 00
 * @sweep CE 0 0 --set8 CE 00 --set8 CF 05
 * @sweep DF 0 0 --set8 DF 05
 * @sweep DF 0 0 --set8 DF 06
 * @mutant s/0x014E82u, 5u/0x014E84u, 5u/
 * @mutant s/0x014E82u, 5u/0x014E82u, 4u/
 * @mutant s/enter(self, 0x22u, 0x20u);/enter(self, 0x22u, 0x22u);/
 * @mutant s/set8(self + OBJ_FLAGS_DE, 0x04u);//
 * @mutant s/enter(self, 0x2Eu, 0x00u);/enter(self, 0x2Eu, 0x02u);/
 * @mutant s/sor2_load_palette(0x015014u);/sor2_load_palette(0x015016u);/
 * @mutant s/enter(self, 0x2Cu, 0x1Au);/enter(self, 0x2Cu, 0x18u);/
 * @mutant s/set8(self + OBJ_FLAGS_DE, 0x08u);/set8(self + OBJ_FLAGS_DE, 0x10u);/
 * @mutant s/clr8(self + OBJ_FLAGS_49, 0x80u);/clr8(self + OBJ_FLAGS_49, 0x40u);/
 * @mutant /^uint8_t sor2_barbon_start_d3/,/^}/s/return sor2_enemy_wait_wake_d3(self, d3);/(void)sor2_enemy_wait_wake_d3(self, d3); return d3;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint8_t d3 = sor2_barbon_start_d3(in->a[2], (uint8_t)in->d[3]);
    return in->wram[(in->a[2] + 0xCFu) & 0xFFFFu] == 1u || d3 == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x014E16u, call, "sor2_barbon_start_d3", 2u)
