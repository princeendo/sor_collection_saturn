/*
 * $013AB2 sor2_kind8_start_state_d3: the enemy in A2 and the dispatcher's
 * D3.B, from the enemy dispatcher ($00DDE6, table $013A5A state $14).
 * The dispatcher hands the D3.B it leaves to the next handler when +$DE
 * bit 4 is set at the return (no area move), so D3.B is compared then:
 * the wield path ($0141E2, whose $00F618 and $004FB2 write D3) never sets
 * it and is not modelled.
 *
 * @every 1
 * @sweep CE 0 9 --set8 CE 00 --set8 CF 00
 * @sweep CE 0 0 --set8 CE 00 --set8 CF 09
 * @sweep DF 0 0 --set8 DF 0A
 * @sweep DF 0 0 --set8 DF 0B
 * @sweep CE 0 0 --set8 CE 00 --set8 CF 03 --set8 D4 00 --set8 D5 05 --max 64
 * @mutant s/START_LAST_ODDS = 0x0Au/START_LAST_ODDS = 0x09u/
 * @mutant s/START_ODDS = 0x013C4Au/START_ODDS = 0x013C4Cu/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x16u);/sor2_w16(self + OBJ_STATE, 0x18u);/
 * @mutant s/set_anim(self, 0x42u);/set_anim(self, 0x40u);/
 * @mutant s/sor2_w16(self + OBJ_WAIT, 0u);//
 * @mutant s/sor2_w16(obj + OBJ_BOX_66, 0x18u);//
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x22u);/sor2_w16(self + OBJ_STATE, 0x20u);/
 * @mutant s/return sor2_enemy_wait_wake_d3(self, d3);/(void)sor2_enemy_wait_wake_d3(self, d3); return d3;/
 * @mutant s/return sor2_kind8_wait_state_d3(self, d3);/(void)sor2_kind8_wait_state_d3(self, d3); return d3;/
 * @mutant s/if (how == 6u) return sor2_kind8_drop_wait_state_d3(self, d3);/if (how == 6u) return d3;/
 * @mutant s/return sor2_kind8_lurk_state_d3(self, d3);/(void)sor2_kind8_lurk_state_d3(self, d3); return d3;/
 * @mutant s/return sor2_kind8_throw_state_d3(self);/(void)sor2_kind8_throw_state_d3(self); return d3;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint8_t d3 = sor2_kind8_start_state_d3(in->a[2], (uint8_t)in->d[3]);
    if ((ref->end.wram[(in->a[2] + 0xDEu) & 0xFFFFu] & 0x10u) == 0u) return true;
    return d3 == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x013AB2u, call, "sor2_kind8_start_state_d3", 2u)
