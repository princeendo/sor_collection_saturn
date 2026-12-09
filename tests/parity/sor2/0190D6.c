/*
 * $0190D6 sor2_kind30_start_state_d3: the enemy in A2, D3.B. The
 * dispatcher hands the D3.B it leaves to the next handler with +$DE bit 4
 * set. Work RAM and D3.B are compared, D3.B only for +$CE 1 to 3: the
 * walk $01930A's D3 is not modelled (it sets no +$DE bit 4, so the area
 * move overwrites D3).
 *
 * @from 68400
 * @every 1
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 02 --setreg D3 5A
 * @mutant s/LEVEL_LAST = 0x0Au/LEVEL_LAST = 0x09u/
 * @mutant s/RECORDS = 0x019134u/RECORDS = 0x019154u/
 * @mutant s/HIGH_UP = 0xFF000000u/HIGH_UP = 0xFF800000u/
 * @mutant s/sor2_w16(self + OBJ_START, 0u);//
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x02u);/sor2_w16(self + OBJ_STATE, 0x04u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x26u);/sor2_w16(self + OBJ_STATE, 0x24u);/
 * @mutant s/drop_in(self, 0x28u);/drop_in(self, 0x2Au);/
 * @mutant s/set_anim(self, 0x1Eu);/set_anim(self, 0x1Cu);/
 * @mutant s/return sor2_enemy_wait_wake_d3(self, d3);/(void)sor2_enemy_wait_wake_d3(self, d3); return d3;/
 * @mutant s/return sor2_kind30_lurk_d3(self, d3);/(void)sor2_kind30_lurk_d3(self, d3); return d3;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint8_t how = in->wram[(in->a[2] + 0xCFu) & 0xFFFFu];
    const uint8_t d3 = sor2_kind30_start_state_d3(in->a[2], (uint8_t)in->d[3]);
    return how == 0u || how > 3u || d3 == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x0190D6u, call, "sor2_kind30_start_state_d3", 2u)
