/*
 * $0203F4 sor2_kind50_dash_start: the object in A2. Its dispatcher reads no register it leaves; work RAM is compared.
 * Calls that end in sound request $0434 and that no replay finishes
 * are skipped (@unreplayable).
 *
 * @route 2p-ms-air
 * @from 125480
 * @unreplayable
 * @every 1
 * @mutant s/0x00070000u);/0x00060000u);/
 * @mutant s/0xFFFFE000u);/0xFFFFF000u);/
 * @mutant s/sor2_w16(self + OBJ_D0, 0x14u);/sor2_w16(self + OBJ_D0, 0x13u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind50_dash_start(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0203F4u, call, "sor2_kind50_dash_start", 2u)
