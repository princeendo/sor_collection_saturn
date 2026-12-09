/*
 * $01639C sor2_signal_start_d3: the enemy in A2, D3.B, from the enemy
 * dispatcher ($00DDE6, table $016350 state $14), which hands the D3.B it
 * leaves to the next handler with +$DE bit 4 set. Work RAM and D3.B are
 * compared, D3.B except for +$CE 2: $016958's D3 is not modelled (it
 * sets no +$DE bit 4, so the area move overwrites D3).
 *
 * @every 1
 * @sweep CE 0 4 --set8 CE 00 --set8 CF 00
 * @sweep CE 0 0 --set8 CE 00 --set8 CF 04
 * @sweep DF 0 0 --set8 DF 0A
 * @sweep DF 0 0 --set8 DF 0B
 * @mutant s/0x0163F6u, 0x0Au/0x0163F8u, 0x0Au/
 * @mutant s/0x0163F6u, 0x0Au/0x0163F6u, 0x09u/
 * @mutant s/enter(self, 0x24u, 0x00u);/enter(self, 0x24u, 0x02u);/
 * @mutant s/enter(self, 0x16u, 0x06u);/enter(self, 0x16u, 0x04u);/
 * @mutant s/clr8(self + OBJ_FLAGS_49, 0x80u);/clr8(self + OBJ_FLAGS_49, 0x40u);/
 * @mutant s/enter(self, 0x02u, 0x00u);/enter(self, 0x04u, 0x00u);/
 * @mutant /^uint8_t sor2_signal_start_d3/,/^}/s/return sor2_enemy_wait_wake_d3(self, d3);/(void)sor2_enemy_wait_wake_d3(self, d3); return d3;/
 * @mutant s/return sor2_signal_lurk_d3(self, d3);/(void)sor2_signal_lurk_d3(self, d3); return d3;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint8_t d3 = sor2_signal_start_d3(in->a[2], (uint8_t)in->d[3]);
    return in->wram[(in->a[2] + 0xCFu) & 0xFFFFu] == 2u || d3 == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x01639Cu, call, "sor2_signal_start_d3", 2u)
