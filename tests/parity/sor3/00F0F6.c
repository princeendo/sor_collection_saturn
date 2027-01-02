/*
 * @try FFFB36.l=100 FFFB46.l=100 A0+80.l=FF..101 FFFB05.b=6..8 A0+1F.b=10..12
 * @try FFFB36.l=100 FFFB46.l=100 A0+80.l=80000000 FFFB05.b=80 A0+94.w=1234 FFFB15.b=5
 * @try FFFB36.l=80000000 FFFB46.l=80000000 A0+80.l=7FFFFFFF
 * @mutant points < => points <=
 * @mutant stage < 7u => stage < 8u
 * @mutant 0x11u ? 7u => 0x11u ? 6u
 * @mutant 0xFFFB36u : 0xFFFB46u => 0xFFFB46u : 0xFFFB36u
 */
#include "sor3_b006.h"
#include "sor3_spec.h"

SOR3_SPEC(00F0F6) {
    (void)ref;
    sor3_score_keep(in->a[0]);
    return true;
}
