/*
 * $0156E0 sor1_both_face: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD950 C0 --set8 FFD951 00 --set8 FFD91C 00 --set8 FFD91D 00 --set8 FFD909 FF --set8 FFC009 FF --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD950 C0 --set8 FFD951 00 --set8 FFD91C 80 --set8 FFD91D 00 --set8 FFD909 00 --set8 FFC009 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD950 C0 --set8 FFD951 00 --set8 FFD91C FF --set8 FFD91D FF --set8 FFD909 02 --set8 FFC009 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD950 C0 --set8 FFD951 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD909 00 --set8 FFC009 FF --setreg A0 FFD900
 * @mutant s/0x8000u) != 0u ? 2u : 0u/0x8000u) != 0u ? 1u : 0u/
 * @mutant s/(object + 9u) \& 0xFDu/(object + 9u) \& 0xFFu/
 * @mutant s/(other + 9u) \& 0xFDu/(other + 9u) \& 0xFFu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_both_face(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0156E0u, call, "sor1_both_face", 0u)
