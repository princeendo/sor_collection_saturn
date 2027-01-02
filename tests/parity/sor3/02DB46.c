/*
 * @try A0+1E.b=0..1 A0+58.b=0..FF/FF A0+DE.b=FE..FF A0+E.w=FFFE..FFFF
 * @try A0+1E.b=FE..FF
 * @mutant 0xCFu => 0xDFu
 * @mutant ^ 1u => ^ 0u
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02DB46) {
    sor3_foe_turned_2ca4a(in->a[0]);
    return true;
}
