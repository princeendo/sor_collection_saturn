/*
 * $01D0E8 sor2_kind14_fuse_state: the charge in A2, the dispatcher's D3.B
 * (for $01D56E). The dispatcher ($00DDE6) reads no register it leaves.
 *
 * @from 17000
 * @every 3
 * @unreplayable
 * @sweep FFFC22 0 0 --set8 5E FF --set8 5F F0 --set8 CE 00 --set8 CF 00
 * @sweep FFFC22 0 0 --set8 AA 7F --set8 CE 00 --set8 CF 00
 * @mutant s/OBJ_STEP) == 2u)/OBJ_STEP) == 3u)/
 * @mutant s/FUSE_GRAVITY = 0x8000u/FUSE_GRAVITY = 0x4000u/
 * @mutant s/WAIT_FUSE_LAST = 0x32u/WAIT_FUSE_LAST = 0x33u/
 * @mutant s/ANIM_FUSE_LAST = 0x42u/ANIM_FUSE_LAST = 0x44u/
 * @mutant s/\& 1u) == 0u) sor2_w32(self + OBJ_MOVE_X/\& 1u) != 0u) sor2_w32(self + OBJ_MOVE_X/
 * @mutant s/if ((vx \& 0x80000000u) != 0u) sor2_w32(self + OBJ_SPEED_X, 0u);//
 * @mutant s/.clamped != 0u) fuse_go_off/.clamped == 0u) fuse_go_off/
 * @mutant s/sor2_twin_hit_test(self, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_fuse_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D0E8u, call, "sor2_kind14_fuse_state", 2u)
