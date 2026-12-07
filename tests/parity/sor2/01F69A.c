/*
 * $01F69A sor2_kind32_start_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01F626), which reads no register it leaves.
 *
 * @from 123700
 * @every 1
 * @sweep FFFC22 0 0 --set8 DF 07
 * @sweep FFFC22 0 0 --set8 DF 03
 * @mutant s/LEVEL_MAX = 5u/LEVEL_MAX = 4u/
 * @mutant s/LEVEL_PARAMS_C0 + 8u \* level/LEVEL_PARAMS_C0 + 4u * level/
 * @mutant s/i < 32u; i++) sor2_w8/i < 31u; i++) sor2_w8/
 * @mutant s/set_anim(self, 0x42u)/set_anim(self, 0x40u)/
 * @mutant s/OBJ_STATE, 0x20u/OBJ_STATE, 0x22u/
 * @mutant s/set8(self + OBJ_FLAGS_DE, 0x08u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_start_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01F69Au, call, "sor2_kind32_start_state", 2u)
