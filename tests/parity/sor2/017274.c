/*
 * $017274 sor2_kind24_chain_step: the enemy in A2, the object whose +$1F
 * links to the slot in A0. Its caller ($017244, six calls in a row)
 * reads A0, the slot, which is compared with the reference's; work RAM
 * is compared.
 *
 * The sweep adds to self's X speed +$40 (which the area move adds to X
 * and clears) so that the area move clamps X.
 *
 * @every 76
 * @from 52400
 * @sweep 40 -4096 4096 --step 256 --max 64
 * @mutant s/SLOT_Y_OFFSET = 0x00400000u/SLOT_Y_OFFSET = 0x00300000u/
 * @mutant s/OBJ_LINK) << 5)/OBJ_LINK) << 4)/
 * @mutant s/if ((f \& 0x10u) == 0u) return slot;/if ((f \& 0x10u) == 0u) {}/
 * @mutant s/if ((f \& 0x01u) == 0u) {/if ((f \& 0x02u) == 0u) {/
 * @mutant s/if (a.clamped == 0u) return slot;/return slot;/
 * @mutant s/sor2_r32(speeds + 4u)/sor2_r32(speeds)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind24_chain_step(in->a[2], in->a[0]) == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x017274u, call, "sor2_kind24_chain_step", 2u)
