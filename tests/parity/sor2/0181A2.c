/*
 * $0181A2 sor2_kind34_crouch: the object in A2. Its dispatcher reads no register it leaves; work RAM is compared.
 *
 * @from 43000
 * @every 1
 * @mutant s/0xFFF80000u);/0xFFF00000u);/
 * @mutant s/set_anim(self, 0x34u);/set_anim(self, 0x36u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_crouch(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0181A2u, call, "sor2_kind34_crouch", 2u)
