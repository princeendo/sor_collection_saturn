/*
 * @returns C
 * @try A0+80.l=0..1 FFFB36.l=0..1 FFFB46.l=0..1
 * @try A0+80.l=1..2 FFFB36.l=2 FFFB46.l=2 FFFF40.l=1 FFFF30.l=1
 * @try A0+80.l=1 FFFB36.l=1 FFFB46.l=1 FFFF40.l=0 FFFF30.l=0
 * @try A0+80.l=1 FFFB36.l=1 FFFB46.l=1 FFFF30.l=0
 * @try A0+80.l=5 FFFB36.l=5 FFFB46.l=5 FFFFD0.l=4..6 FFFFC0.l=4..6
 * @try A0+80.l=80000000 FFFB36.l=80000000 FFFB46.l=80000000
 * @try A0+80.l=7 FFFB36.l=7 FFFB46.l=100
 * @try A0+80.l=7 FFFB36.l=100 FFFB46.l=7
 * @mutant i < 10u => i < 9u
 * @mutant points > => points >=
 * @mutant 0xFFFFC0u => 0xFFFFD0u
 * @mutant 0xFFFB36u : 0xFFFB46u => 0xFFFB46u : 0xFFFB36u
 */
#include "sor3_b006.h"
#include "sor3_spec.h"

SOR3_SPEC(00F148) {
    return sor3_score_ranks(in->a[0]) == sor3_flag(ref, 'C');
}
