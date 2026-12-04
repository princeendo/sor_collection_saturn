/*
 * $00570A sor2_free_slot_chain: the object in A2. The original restores
 * D0 and A0, so its callers read no register it leaves; only work RAM is
 * compared.
 *
 * @every 1
 * @sweep 1E -2 2
 * @mutant s/if (next > 0) {/if (next > 0x10) {/
 * @mutant s/if (next <= 0) break;/break;/
 * @mutant s/    sor2_w8(self + LINK, 0u);//
 * @mutant s/            sor2_w8(slot + LINK, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_free_slot_chain(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00570Au, call, "sor2_free_slot_chain", 2u)
