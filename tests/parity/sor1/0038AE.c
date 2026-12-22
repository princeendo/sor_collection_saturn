/*
 * $0038AE sor1_gravity_slow_fall: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB824 FF --set8 FFB825 FF --set8 FFB826 80 --set8 FFB827 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB8A4 FF --set8 FFB8A5 FF --set8 FFB8A6 80 --set8 FFB8A7 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB8A4 00 --set8 FFB8A5 00 --set8 FFB8A6 00 --set8 FFB8A7 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB824 00 --set8 FFB825 01 --set8 FFB826 80 --set8 FFB827 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB8A4 00 --set8 FFB8A5 01 --set8 FFB8A6 80 --set8 FFB8A7 00 --setreg A0 FFFFB880
 * @mutant s/0x8800u/0x8000u/
 * @mutant s/0x80000000u) != 0u/0x80000000u) == 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_gravity_slow_fall(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0038AEu, call, "sor1_gravity_slow_fall", 0u)
