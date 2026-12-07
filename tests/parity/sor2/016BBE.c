/*
 * $016BBE sor2_kind24_start_state: the enemy in A2. The dispatcher reads
 * no register it leaves. The sweeps set +$CE's low byte to 1, 2, 3 and 4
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
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_start_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x016BBEu, call, "sor2_kind24_start_state", 2u)
