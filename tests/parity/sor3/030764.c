/*
 * @returns D0.b
 * @try A0+A0.w=? x8
 * @mutant 14097u => 14098u
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(030764) {
    return sor3_object_random(in->a[0]) == (uint8_t)ref->end.d[0];
}
