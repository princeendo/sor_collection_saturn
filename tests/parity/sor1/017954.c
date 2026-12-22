/*
 * $017954 sor1_speed_61: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD952 00 --set8 FFD953 17 --set8 FFD961 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD952 00 --set8 FFD953 17 --set8 FFD961 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD952 00 --set8 FFD953 1F --set8 FFD961 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD952 00 --set8 FFD953 1F --set8 FFD961 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD952 00 --set8 FFD953 20 --set8 FFD961 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD952 00 --set8 FFD953 20 --set8 FFD961 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD952 80 --set8 FFD953 00 --set8 FFD961 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD952 80 --set8 FFD953 00 --set8 FFD961 01 --setreg A0 FFD900
 * @mutant s/< 0x20u) !=/< 0x18u) !=/
 * @mutant s/< 0x20u) !=/<= 0x20u) !=/
 * @mutant s/< 0x20u) !=/< 0x20u) ==/
 * @mutant s/0xFFFF0000u : 0x00010000u/0xFFFF0000u : 0x00020000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_speed_61(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x017954u, call, "sor1_speed_61", 0u)
