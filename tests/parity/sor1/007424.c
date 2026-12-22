/*
 * $007424 sor1_hit_45: the object A0, the other A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 44 --set8 FFD940 00 --set8 FFB87C 11 --set8 FFB87D 22 --set8 FFB87E 33 --set8 FFB87F 44 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFD900 45 --set8 FFD940 00 --set8 FFB87C 11 --set8 FFB87D 22 --set8 FFB87E 33 --set8 FFB87F 44 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFD900 45 --set8 FFD940 01 --set8 FFB87C 11 --set8 FFB87D 22 --set8 FFB87E 33 --set8 FFB87F 44 --setreg A0 FFD900 --setreg A1 FFB800
 * @mutant s/0x45u ||/0x44u ||/
 * @mutant s/0x40u) != 0u/0x40u) == 0u/
 * @mutant s/0x7Du, 1u/0x7Du, 2u/
 * @mutant s/0x7Eu, 0u/0x7Eu, 1u/
 * @mutant s/0x7Cu, 0u/0x7Cu, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_hit_45(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x007424u, call, "sor1_hit_45", 0u)
