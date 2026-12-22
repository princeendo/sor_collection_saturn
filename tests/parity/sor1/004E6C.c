/*
 * $004E6C sor1_strength_add: the player A0, the amount D7. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB832 00 --set8 FFB833 50 --setreg A0 FFFFB800 --setreg D7 FFF6
 * @sweep FFFF00 0 0 --set8 FFB832 00 --set8 FFB833 50 --setreg A0 FFFFB800 --setreg D7 20
 * @sweep FFFF00 0 0 --set8 FFB832 00 --set8 FFB833 30 --setreg A0 FFFFB800 --setreg D7 1F
 * @sweep FFFF00 0 0 --set8 FFB832 00 --set8 FFB833 30 --setreg A0 FFFFB800 --setreg D7 20
 * @sweep FFFF00 0 0 --set8 FFB832 00 --set8 FFB833 30 --setreg A0 FFFFB800 --setreg D7 21
 * @sweep FFFF00 0 0 --set8 FFB832 00 --set8 FFB833 05 --setreg A0 FFFFB800 --setreg D7 FFFB
 * @sweep FFFF00 0 0 --set8 FFB832 00 --set8 FFB833 05 --setreg A0 FFFFB800 --setreg D7 FFFA
 * @sweep FFFF00 0 0 --set8 FFB832 00 --set8 FFB833 21 --setreg A0 FFFFB800 --setreg D7 FFFE
 * @sweep FFFF00 0 0 --set8 FFB8B2 00 --set8 FFB8B3 47 --setreg A0 FFFFB880 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FFB8B2 00 --set8 FFB8B3 08 --setreg A0 FFFFB880 --setreg D7 FFF0
 * @sweep FFFF00 0 0 --set8 FFB8B2 00 --set8 FFB8B3 07 --setreg A0 FFFFB880 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FFB8B2 00 --set8 FFB8B3 50 --setreg A0 FFFFB880 --setreg D7 0
 * @mutant s/strength = 0u;/strength = 1u;/
 * @mutant s/> 0x50u) strength = 0x50u/> 0x50u) strength = 0x4Fu/
 * @mutant s/10u - (strength >> 3)/9u - (strength >> 3)/
 * @mutant s/0x004ED8u : 0x004F02u/0x004ED8u : 0x004ED8u/
 * @mutant s/0xFF605Au : 0xFF608Eu/0xFF605Au : 0xFF605Au/
 * @mutant s/to + 16u, sor1/to + 14u, sor1/
 * @mutant s/0xFFFC0Cu : 0xFFFC10u/0xFFFC0Cu : 0xFFFC0Cu/
 * @mutant s/strength \& 7u/strength \& 3u/
 * @mutant s/0x004F2Cu/0x004F30u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_strength_add(in->a[0], (uint16_t)in->d[7]);
    return true;
}

SOR1_PARITY_ENTRY(0x004E6Cu, call, "sor1_strength_add", 0u)
