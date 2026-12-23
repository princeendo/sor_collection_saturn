/*
 * $0190EA sor1_bands_scroll: the plane A1, its lines A2, the camera's X D0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFE00E 00 --set8 FFE00F 00 --set8 FF59FE 12 --set8 FF59FF 34 --set8 FF5BFE 12 --set8 FF5BFF 34
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFE00E 00 --set8 FFE00F 08
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02 --setreg A2 FF5000
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --setreg D0 8123
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFE044 00 --set8 FFE045 00 --set8 FFE046 00 --set8 FFE047 03 --set8 FFE04C 00 --set8 FFE04D 03 --set8 FFE04E 00 --set8 FFE04F 04 --set8 FFE00E 00 --set8 FFE00F 01 --setreg A1 FFFFE000 --setreg A2 FF5000
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE144 00 --set8 FFE145 00 --set8 FFE146 00 --set8 FFE147 03 --set8 FFE14C 70 --set8 FFE14D 00 --set8 FFE14E 00 --set8 FFE14F 02 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFE144 00 --set8 FFE145 01 --set8 FFE146 00 --set8 FFE147 02 --set8 FFE14C 00 --set8 FFE14D 01 --set8 FFE14E 00 --set8 FFE14F 02 --set8 FFE158 00 --set8 FFE159 01 --set8 FFE15E 00 --set8 FFE15F 03 --set8 FFE160 FF --set8 FFE161 FC --set8 FFE1A8 01 --set8 FFE1A9 20 --set8 FFE002 01 --set8 FFE003 56 --set8 FFE006 01 --set8 FFE007 50 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFE144 00 --set8 FFE145 01 --set8 FFE146 00 --set8 FFE147 02 --set8 FFE14C 00 --set8 FFE14D 01 --set8 FFE14E 00 --set8 FFE14F 02 --set8 FFE158 00 --set8 FFE159 01 --set8 FFE15E 00 --set8 FFE15F 03 --set8 FFE160 FF --set8 FFE161 FC --set8 FFE1A8 02 --set8 FFE1A9 20 --set8 FFE002 01 --set8 FFE003 56 --set8 FFE006 01 --set8 FFE007 50 --setreg A1 FFFFE100
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE044 00 --set8 FFE045 00 --set8 FFE046 00 --set8 FFE047 03 --set8 FFE04C 7F --set8 FFE04D FF --set8 FFE04E 00 --set8 FFE04F 02 --setreg D0 00000004 --setreg A1 FFFFE000
 * @mutant s/> 0x7FFF ? product/> 0x7FFF ? scroll/
 * @mutant s/2u + 2u;/2u + 1u;/
 * @mutant s/stage == 4u \&\&/stage == 3u \&\&/
 * @mutant s/0xE100u;/0xE000u;/
 * @mutant s/0x019196u/0x019198u/
 * @mutant s/ - sor1_r16(0xFFE006u)//
 * @mutant s/band + 12u, sor1_r16(band + 10u)/band + 12u, 0u/
 * @mutant s/band + 14u, sor1_r16(plane + 0x0Eu)/band + 14u, sor1_r16(plane + 0x10u)/
 * @mutant s/band + 16u, sor1_r16(plane + 0x12u)/band + 16u, sor1_r16(plane + 0x10u)/
 * @mutant s/moving ? sor1_r16(lines) : 0u/0u/
 * @mutant s/0xAAu, 0u - speed/0xAAu, speed/
 * @mutant s/frames != 0u ? frames :/frames != 1u ? frames :/
 * @mutant s/0xFFE00Eu) + roll/0xFFE00Eu) + speed/
 * @mutant s/0xFFE012u, sor1_r32(0xFFE00Eu)/0xFFE012u, sor1_r32(0xFFE00Au)/
 * @mutant s/stage == 2u) {/stage == 9u) {/
 * @mutant s/!= 0u ? 6u : 0u)/!= 0u ? 4u : 0u)/
 * @mutant s/i < 256u/i < 255u/
 * @mutant s/a ? 0xFF5A00u/a ? 0xFF5900u/
 * @mutant s/0xE000u;/0xE100u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_bands_scroll(in->a[1], in->a[2], (uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0190EAu, call, "sor1_bands_scroll", 0u)
