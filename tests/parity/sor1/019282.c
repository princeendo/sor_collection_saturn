/*
 * $019282 sor1_camera_shake: the plane A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA44 00 --set8 FFFA45 01
 * @sweep FFFF00 0 0 --set8 FFFA44 01 --set8 FFFA45 01
 * @sweep FFFF00 0 0 --set8 FFFA44 01 --set8 FFFA45 02
 * @sweep FFFF00 0 0 --set8 FFFA44 01 --set8 FFFA45 03
 * @mutant s/? 3u : 0xFFFDu/? 0xFFFDu : 3u/
 * @mutant s/left == 0u) sor1/left == 1u) sor1/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_camera_shake(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x019282u, call, "sor1_camera_shake", 0u)
