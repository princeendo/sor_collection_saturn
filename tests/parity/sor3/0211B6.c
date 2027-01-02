/*
 * @returns C
 * @try A0+6F.b=7F..80 A0+C.w=0..E/2 A0+58.b=FF A0+5A.b=0
 * @try A0+6F.b=FF A0+C.w=1 A0+58.b=0 A0+5A.b=FF A0+E.w=10..11
 * @mutant 0xCFu => 0xDFu
 * @mutant 0xF00200u => 0xFF0200u
 * @mutant 0x24u => 0x26u
 * @mutant / 2u => / 4u
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(0211B6) {
    return sor3_foe_beaten_211b6(in->a[0]) == sor3_flag(ref, 'C');
}
