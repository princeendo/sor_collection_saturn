/*
 * $003510 sor2_bg_scroll_fall_accel: Stage 4, sections $0A-$14, through
 * $003162's jump; no register its callers read changes. Work RAM is
 * compared. The sweeps set a negative speed $FFFC74 and one at its top
 * ($11).
 *
 * @from 54300
 * @every 11
 * @sweep FFFC22 0 0 --or8 FFFC74 80
 * @sweep FFFC22 0 0 --set8 FFFC74 00 --set8 FFFC75 11
 * @mutant s/if ((speed \& 0x80000000u) != 0u) return;//
 * @mutant s/== 0x11u) return;/== 0x12u) return;/
 * @mutant s/+ 0x100u)/+ 0x200u)/
 * @mutant s/sor2_r32(BACK_Y) + speed/sor2_r32(BACK_Y) - speed/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_bg_scroll_fall_accel();
    return true;
}

SOR2_PARITY_ENTRY(0x003510u, call, "sor2_bg_scroll_fall_accel", 0u)
