/*
 * $01A904 sor2_kind32_wait: the object in A2. Its dispatcher reads no
 * register it leaves; work RAM is compared. The wake ends in sound
 * request $0102, which reads the Z80 bus; that capture replays and is
 * compared since 2026-12-07. The sweep sets X 0 and the scroll $FFFC22
 * to $17E-$182, across the wake's threshold $180.
 *
 * @from 24800
 * @every 1
 * @sweep FFFC22 382 386 --set8 20 00 --set8 21 00 --set8 FFFC22 00 --set8 FFFC23 00 --max 4
 * @mutant s/screen_x(self) < 0x180)/screen_x(self) < 0x170)/
 * @mutant s/sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));/sor2_w32(self + OBJ_MOVE_X, 0u);/
 * @mutant s/screen_x(self) < 0x180)/screen_x(self) < 0x181)/
 * @mutant /^void sor2_kind32_wait/,/^}/s/\& 0x7FFFu)/\& 0xFFFFu)/
 * @mutant /^void sor2_kind32_wait/,/^}/s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 * @mutant /^void sor2_kind32_wait/,/^}/s/or8(self + OBJ_FLAGS_49, 0x80u);/or8(self + OBJ_FLAGS_49, 0x40u);/
 * @mutant /^void sor2_kind32_wait/,/^}/s/clear8(self + OBJ_FLAGS_DE, 0x01u);/clear8(self + OBJ_FLAGS_DE, 0x02u);/
 * @mutant s/SOUND_WAKE_20 = 0x0102u/SOUND_WAKE_20 = 0x0103u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_wait(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A904u, call, "sor2_kind32_wait", 2u)
