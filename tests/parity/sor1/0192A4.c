/*
 * $0192A4 sor1_camera_release: the plane A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA1B 01 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFE002 01 --set8 FFE003 00 --set8 FFE004 00 --set8 FFE005 00 --set8 FFE102 01 --set8 FFE103 00 --set8 FFE104 00 --set8 FFE105 00
 * @sweep FFFF00 0 0 --set8 FFFA1B 01 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFE002 05 --set8 FFE003 00 --set8 FFE004 00 --set8 FFE005 00 --set8 FFE102 05 --set8 FFE103 00 --set8 FFE104 00 --set8 FFE105 00
 * @sweep FFFF00 0 0 --set8 FFFA1B 01 --set8 FFFF02 00 --set8 FFFF03 06
 * @sweep FFFF00 0 0 --set8 FFFA1B 01 --set8 FFFF02 00 --set8 FFFF03 06 --setreg A1 FFE000
 * @sweep FFFF00 0 0 --set8 FFFA1B 01 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFE026 12 --set8 FFE027 34 --set8 FFE028 56 --set8 FFE029 78 --setreg A1 FFE000
 * @mutant s/!= 6u/!= 5u/
 * @mutant s/== 0u ? lowest : 0u/== 0u ? lowest : lowest/
 * @mutant s/0x500u - /0x501u - /
 * @mutant s/\& 1u) == 0u) return/\& 2u) == 0u) return/
 * @mutant s/0xFFE0A2u, sor1_r32(0xFFE026u)/0xFFE0A2u, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_camera_release(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x0192A4u, call, "sor1_camera_release", 0u)
