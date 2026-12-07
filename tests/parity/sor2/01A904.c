/*
 * $01A904 sor2_kind32_wait: the object in A2. Its dispatcher reads no
 * register it leaves; work RAM is compared. The wake ends in sound
 * request $0102, which no replay finishes (the Z80 bus): that call is
 * skipped (@unreplayable) and the wake has no check here.
 *
 * @from 24800
 * @every 1
 * @unreplayable
 * @mutant s/screen_x(self) < 0x180)/screen_x(self) < 0x170)/
 * @mutant s/sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));/sor2_w32(self + OBJ_MOVE_X, 0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_wait(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A904u, call, "sor2_kind32_wait", 2u)
