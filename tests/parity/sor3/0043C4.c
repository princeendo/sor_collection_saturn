/*
 * @try A0+60.w=0
 * @try A0+60.w=E000 A0+1F.b=?
 * @try A0+60.w=E001..E002
 * @try A0+DF.b=2..8
 * @try A0+DF.b=FF A0+60.w=DF00..E000/100 A0+1F.b=0..3
 * @mutant who > 0xE000u => who >= 0xE000u
 * @mutant who == 0u || =>
 * @mutant 2u * sor3_r8( => sor3_r8(
 * @mutant strength > 3u => strength > 4u
 * @mutant strength > 6u => strength >= 6u
 * @mutant > 3u) points += 200u => > 3u) points += 100u
 * @mutant > 6u) points += 200u => > 6u) points += 100u
 * @mutant 0x86u) | 1u => 0x86u) & 1u
 * @mutant 0x94u, 1u => 0x94u, 2u
 * @mutant add16(player + 0x96u, 1u); =>
 * @mutant 0xCCu, 1u => 0xCCu, 2u
 * @mutant sor3_points_life(player); =>
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(0043C4) {
    sor3_foe_points_0043c4(in->a[0]);
    return true;
}
