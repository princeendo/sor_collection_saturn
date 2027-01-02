/*
 * @try A0+DF.b=0..7 A0+CE.w=0..1
 * @try A0+DF.b=FF A0+CE.w=8000
 * @try A0+E.w=0..1 A0+1E.b=0..80/80 A0+58.b=0..80/80 A0+5A.b=0 A0+CE.w=0..1
 * @try A0+BF.b=0..1 A0+DE.b=0 A0+CE.w=0..1
 * @mutant 12u), 12u => 12u), 9u
 * @mutant 0xCEu) != 0u => 0xCEu) == 1u
 * @mutant 0x84u => 0x80u
 * @mutant 0x90u => 0x80u
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(018E9A) {
    (void)ref;
    sor3_foe_18e9a(in->a[0]);
    return true;
}
