/*
 * @try A0+DF.b=0..7
 * @try A0+DF.b=7F..80 A0+1E.b=FF A0+5A.b=FF A0+58.b=FF A0+DE.b=0 A0+E.w=FFFE
 * @try A0+DF.b=5 A0+1E.b=0 A0+E.w=FFFF
 * @mutant strength = 5u => strength = 4u
 * @mutant 0x3104u => 0x3102u
 * @mutant force[2] => force[1]
 * @mutant | 2u => | 3u
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(014202) {
    sor3_foe_start_14202(in->a[0]);
    return true;
}
