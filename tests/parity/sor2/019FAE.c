/*
 * $019FAE sor2_kind32_walk_step: the enemy in A2. Its only caller
 * ($019E36) reads no register it leaves.
 *
 * @from 24900
 * @every 1
 * @sweep D2 0 7 --max 32
 * @sweep D6 -64 64 --step 16 --set8 D6 FF --max 16
 * @mutant s/((uint8_t)(0u - sign) \& 0x80u) != 0u/((uint8_t)(0u - sign) \& 0x80u) == 0u/
 * @mutant s/if (sign == 0u) return 0u;/if (sign == 0u) return 1u;/
 * @mutant s/>> 4);/>> 3);/
 * @mutant s/sor2_w16(self + OBJ_STUCK, 1u)/sor2_w16(self + OBJ_STUCK, 2u)/
 * @mutant s/| facing));/));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_walk_step(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x019FAEu, call, "sor2_kind32_walk_step", 2u)
