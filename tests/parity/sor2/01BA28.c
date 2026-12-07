/*
 * $01BA28 sor2_kind22_hold: the object in A2. Its dispatcher reads no register it leaves; work RAM is compared.
 * The throw ends in sound request $0210, which no replay finishes (the
 * Z80 bus): those calls are skipped (@unreplayable), unchecked here.
 *
 * @from 42040
 * @unreplayable
 * @every 1
 * @mutant s/set_anim(self, 0x30u);/set_anim(self, 0x32u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 * @mutant s/test_clear8(held + OBJ_FLAGS_49, 0x10u)) {/1) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_hold(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BA28u, call, "sor2_kind22_hold", 2u)
