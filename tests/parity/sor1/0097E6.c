/*
 * $0097E6 sor1_near_screen: the object A0; D0, and Z clear when near.
 *
 * @sweep FFB828 0 0 --set8 FFB828 00 --set8 FFB829 70 --setreg A0 FFB800
 * @sweep FFB828 0 0 --set8 FFB828 01 --set8 FFB829 CF --setreg A0 FFB800
 * @sweep FFB828 0 0 --set8 FFB828 01 --set8 FFB829 D0 --setreg A0 FFB800
 * @sweep FFB828 0 0 --set8 FFB828 00 --set8 FFB829 6F --setreg A0 FFB800
 * @mutant s/>= 0x70u/> 0x70u/
 * @mutant s/< 0x1D0u/<= 0x1D0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const bool near = sor1_near_screen(in->a[0]);
    return near == ((ref->end.sr & 4u) == 0u) && ref->end.d[0] == (near ? 1u : 0u);
}

SOR1_PARITY_ENTRY(0x0097E6u, call, "sor1_near_screen", 0u)
