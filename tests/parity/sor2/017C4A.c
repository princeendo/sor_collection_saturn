/*
 * $017C4A sor2_kind34_knocked_down: the object in A2. Its dispatcher reads no register it leaves; work RAM is compared.
 *
 * @from 42480
 * @every 3
 * @mutant s/frame == 4u || frame == 3u || frame == 2u/frame == 4u || frame == 3u/
 * @mutant s/speed + 0x00007000u/speed + 0x00006000u/
 * @mutant s/sor2_w16(self + OBJ_50, 0x14u);/sor2_w16(self + OBJ_50, 0x15u);/
 * @mutant s/0xFFFC0000u);/0xFFFB0000u);/
 * @mutant s/set_anim(self, 0x18u);/set_anim(self, 0x1Au);/
 * @mutant s/sor2_w16(self + OBJ_6C, 0x1509u);/sor2_w16(self + OBJ_6C, 0x1508u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_knocked_down(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x017C4Au, call, "sor2_kind34_knocked_down", 2u)
