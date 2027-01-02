/*
 * @try A0+40.w=100 FFF65E.w=FB..105 FFF515.b=0
 * @try A0+40.w=8000 FFF65E.w=0
 * @mutant <= 4u => < 4u
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(021DD4) {
    sor3_rim_reached_21dd4(in->a[0]);
    return true;
}
