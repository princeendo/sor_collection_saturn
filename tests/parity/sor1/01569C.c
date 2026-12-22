/*
 * $01569C sor1_other_with: the object A0, the pair D0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD950 C0 --set8 FFD951 00 --set8 FFD910 01 --set8 FFD911 23 --set8 FFD912 45 --set8 FFD913 67 --set8 FFD914 00 --set8 FFD915 34 --set8 FFD916 56 --set8 FFD917 78 --set8 FFD918 FF --set8 FFD919 E8 --set8 FFD91A 9A --set8 FFD91B BC --setreg A0 FFD900 --setreg D0 0
 * @sweep FFFF00 0 0 --set8 FFD950 C0 --set8 FFD951 00 --set8 FFD910 01 --set8 FFD911 23 --set8 FFD912 45 --set8 FFD913 67 --set8 FFD914 00 --set8 FFD915 34 --set8 FFD916 56 --set8 FFD917 78 --set8 FFD918 FF --set8 FFD919 E8 --set8 FFD91A 9A --set8 FFD91B BC --setreg A0 FFD900 --setreg D0 1
 * @sweep FFFF00 0 0 --set8 FFD950 C0 --set8 FFD951 00 --set8 FFD910 01 --set8 FFD911 23 --set8 FFD912 45 --set8 FFD913 67 --set8 FFD914 00 --set8 FFD915 34 --set8 FFD916 56 --set8 FFD917 78 --set8 FFD918 FF --set8 FFD919 E8 --set8 FFD91A 9A --set8 FFD91B BC --setreg A0 FFD900 --setreg D0 2
 * @mutant s/pair \* 4u/pair * 2u/
 * @mutant s/other + 0x18u) + sor1_be16(add + 2)/other + 0x18u) + sor1_be16(add)/
 * @mutant s/other + 0x10u) + sor1_be16(add)/other + 0x10u) + sor1_be16(add + 2)/
 * @mutant s/i < 0x1Cu/i < 0x18u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_other_with(in->a[0], (uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x01569Cu, call, "sor1_other_with", 0u)
