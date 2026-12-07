/*
 * $019924 sor2_kind30_lurk: the object in A2. Its dispatcher reads no register it leaves; work RAM is compared.
 *
 * @from 68500
 * @every 1
 * @mutant s/t.dx > 0x50u)/t.dx > 0x40u)/
 * @mutant s/set_anim(self, 0x1Eu);/set_anim(self, 0x1Cu);/
 * @mutant s/or8(self + OBJ_FLAGS_DE, 0x10u);/or8(self + OBJ_FLAGS_DE, 0x20u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_lurk(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x019924u, call, "sor2_kind30_lurk", 2u)
