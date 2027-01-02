/*
 * @try A0+44.w=100 FFF660.w=FB..105 FFF515.b=1
 * @try A0+44.w=8000 FFF660.w=0
 * @mutant <= 4u => < 4u
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(021DEE) {
    sor3_rim_left_21dee(in->a[0]);
    return true;
}
