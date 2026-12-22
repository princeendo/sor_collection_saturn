/*
 * $0021B4 sor1_blow_holds: the player A0; Z clear while held.
 *
 * @sweep FFFF00 0 0 --set8 FFB859 80 --set8 FFB84F 02 --set8 FFB87C 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB859 80 --set8 FFB84F 01 --set8 FFB87C 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB859 00 --set8 FFB84F 00 --set8 FFB87C 02 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB859 00 --set8 FFB84F 00 --set8 FFB87C 01 --setreg A0 FFB800
 * @mutant s/0x4Fu, 4u/0x4Fu, 5u/
 * @mutant s/!= 2u) return false/!= 2u) return true/
 * @mutant s/flags \& 0x7Fu/flags/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_blow_holds(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x0021B4u, call, "sor1_blow_holds", 0u)
