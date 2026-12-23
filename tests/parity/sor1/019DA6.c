/*
 * $019DA6 sor1_planes_vblank: no argument (A1 is the data port). No result.
 *
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 23 --set8 FFE102 00 --set8 FFE103 45
 * @sweep FFFF00 0 0 --set8 FFE002 00 --set8 FFE003 00 --set8 FFE102 80 --set8 FFE103 00
 * @mutant s/0x74000003u/0x74020003u/
 * @mutant s/0u - sor1_r16(0xFFE002u)/0u + sor1_r16(0xFFE002u)/
 * @mutant s/0u - sor1_r16(0xFFE102u)/0u - sor1_r16(0xFFE002u)/
 * @mutant s/    sor1_planes_send();//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    (void)ref;
    sor1_planes_vblank();
    return true;
}

SOR1_PARITY_ENTRY(0x019DA6u, call, "sor1_planes_vblank", 0u)
