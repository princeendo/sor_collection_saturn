/*
 * @returns D0.w
 * @try A0+A0.w=? x6
 * @mutant 5u * => 4u *
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02FBD6) {
    return sor3_own_random_2f1c0(in->a[0]) == (uint16_t)ref->end.d[0];
}
