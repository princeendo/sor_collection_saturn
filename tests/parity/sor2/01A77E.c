/*
 * $01A77E sor2_kind20_hover_wait: the enemy in A2. The dispatcher reads
 * no register it leaves; work RAM is compared.
 *
 * @route 1p-brawl
 * @from 28600
 * @every 1
 * @mutant s/if (n != 0u) return;/if (n != 1u) return;/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x0002u);/sor2_w16(self + OBJ_STATE, 0x0004u);/
 * @mutant s/    sor2_kind32_hover(self);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_hover_wait(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A77Eu, call, "sor2_kind20_hover_wait", 2u)
