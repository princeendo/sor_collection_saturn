/*
 * @returns D0.w
 * @try A2+40.w=100 A0+40.w=F0..120/10 D4.w=10 A2+44.w=100 A0+44.w=F0..110/10 FFF515.b=0
 * @try A2+40.w=100 A0+40.w=100 D4.w=FFD0..FFF0/10 A2+44.w=100 A0+44.w=E0
 * @mutant AT_RIM, 1u => AT_RIM, 0u
 * @mutant + beside) => - beside)
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(021EC6) {
    return sor3_way_beside_21ec6(in->a[0], in->a[2], (uint16_t)in->d[4]) == (uint16_t)ref->end.d[0];
}
