/*
 * $01CFEC sor2_kind14_hit: the enemy in A2. The dispatcher reads no
 * register it leaves; work RAM and the sound requests are compared.
 *
 * @every 1
 * @from 19140
 * @sweep FFFC22 0 0 --set8 CA FF
 * @mutant s/set_anim(self, 0x0014u);/set_anim(self, 0x0016u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x000Au);/sor2_w16(self + OBJ_STATE, 0x0008u);/
 * @mutant s/if (sor2_r8(self + OBJ_SPLIT) == 0u) {/if (sor2_r8(self + OBJ_SPLIT) == 1u) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_hit(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CFECu, call, "sor2_kind14_hit", 2u)
