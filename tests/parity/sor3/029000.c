/*
 * @try A0+CE.w=0..6 A0+AB.b=5 A0+DE.b=FF A0+E.w=FFFE..FFFF
 * @try A0+CE.w=8002
 * @try A0+DF.b=0..8
 * @try A0+DF.b=7F..80
 * @mutant 7u); => 8u);
 * @mutant way == 4u ? 2u => way == 4u ? 4u
 * @mutant way >= 3u => way >= 2u
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(029000) {
    sor3_foe_29000(in->a[0]);
    return true;
}
