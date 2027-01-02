/*
 * @try A0+CE.w=0..2 A0+DF.b=8 A0+58.b=0 A0+DE.b=FF A0+1E.b=0
 * @try A0+CE.w=100..101 A0+DF.b=9..A
 * @try A0+CE.w=1 A0+DF.b=FF A0+E.w=20..21
 * @try A0+DF.b=0..9
 * @mutant == 1u; => == 2u;
 * @mutant 0x404u => 0x405u
 * @mutant (strength > 9u ? 9u => (strength > 9u ? 8u
 * @mutant 0xFFFF0000u => 0xFFFE0000u
 * @mutant object + 0x0Eu)); => object + 0x0Eu) ^ 1u);
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(02777A) {
    sor3_foe_start_2777a(in->a[0]);
    return true;
}
