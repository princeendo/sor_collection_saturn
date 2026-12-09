/*
 * $016BBE sor2_kind24_start_state_d3: the enemy in A2, D3.B. The
 * dispatcher hands the D3.B it leaves to the next handler with +$DE bit 4
 * set. Work RAM and D3.B are compared, D3.B only for +$CE 1 to 3: the
 * walk $016DD6's D3 is not modelled (it sets no +$DE bit 4, so the area
 * move overwrites D3). The sweeps set +$CE's low byte to 1, 2, 3 and 4
 * and the level to $0A (with +$C0 5). State $28 from case 3 is
 * overwritten by the spring's $2A, so it has no mutant.
 *
 * @from 52300
 * @every 1
 * @sweep FFFC22 0 0 --set8 CF 01
 * @sweep FFFC22 0 0 --set8 CF 02
 * @sweep FFFC22 0 0 --set8 CF 03
 * @sweep FFFC22 0 0 --set8 CF 04 --set8 CE 01
 * @sweep FFFC22 0 0 --set8 DF 0A --set8 C0 05
 * @mutant s/if (level > 9u) level = 9u;/if (level > 10u) level = 10u;/
 * @mutant s/(uint32_t)level \* 32u/(uint32_t)level * 16u/
 * @mutant s/sor2_w16(self + OBJ_CRY, 0u);//
 * @mutant s/(uint8_t)sor2_r16(self + OBJ_MOVE)/(uint8_t)(sor2_r16(self + OBJ_MOVE) >> 8)/
 * @mutant s/raise_hidden(self, 0x26u)/raise_hidden(self, 0x24u)/
 * @mutant s/clr8(self + OBJ_0A, 0x80u)/clr8(self + OBJ_0A, 0x00u)/
 * @mutant s/set_anim(self, 0x30u)/set_anim(self, 0x32u)/
 * @mutant s/set8(self + OBJ_0A, 0x80u)/set8(self + OBJ_0A, 0x40u)/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x24u)/sor2_w16(self + OBJ_STATE, 0x26u)/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x2Au)/sor2_w16(self + OBJ_STATE, 0x28u)/
 * @mutant s/sor2_sound_request(SOUND_SPRING)/sor2_sound_request(0x043Eu)/
 * @mutant s/return sor2_enemy_wait_wake_d3(self, d3);/(void)sor2_enemy_wait_wake_d3(self, d3); return d3;/
 * @mutant s/return sor2_kind24_lurk_d3(self);/(void)sor2_kind24_lurk_d3(self); return d3;/
 * @mutant s/return spring(self);/(void)spring(self); return d3;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint8_t how = in->wram[(in->a[2] + 0xCFu) & 0xFFFFu];
    const uint8_t d3 = sor2_kind24_start_state_d3(in->a[2], (uint8_t)in->d[3]);
    return how == 0u || how > 3u || d3 == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x016BBEu, call, "sor2_kind24_start_state_d3", 2u)
