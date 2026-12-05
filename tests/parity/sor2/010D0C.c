/*
 * $010D0C $sor2_item_knocked_off: the object in A2. Its caller $010AF0 reads no register it
 * leaves; work RAM is compared.
 *
 * @every 1
 * @mutant s/^        sor2_w32(self + OBJ_SPEED_Z, vz + GRAVITY);/        sor2_w32(self + OBJ_SPEED_Z, vz + 0x4100u);/
 * @mutant s/(int32_t)sor2_r32(self + OBJ_SPEED_X) >> 1/(int32_t)sor2_r32(self + OBJ_SPEED_X) >> 2/
 * @mutant s/sor2_w32(self + OBJ_SHADOW_X, sor2_r32(self + OBJ_FROM_X));//
 * @mutant s/if ((drop \& 0x80u) == 0u) {/if ((drop \& 0x40u) == 0u) {/
 * @mutant s/if (p1 == 0u || p1 >= 0x32u) return;/if (p1 == 0u || p1 >= 0x02u) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_item_knocked_off(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x010D0Cu, call, "sor2_item_knocked_off", 2u)
