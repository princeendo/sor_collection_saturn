/*
 * @returns D0.w
 * @try A2+40.w=0 A0+40.w=8000
 * @try A2+40.w=7000 A0+40.w=9000
 * @try A2+40.w=100 A0+40.w=FF..101 A2+44.w=200 A0+44.w=1F0..210/10
 * @mutant apart(object, other, 0x40u) + =>
 * @mutant ? (uint16_t)(0u - way) : way => ? way : way
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(02FD0C) {
    return sor3_distance(in->a[0], in->a[2]) == (uint16_t)ref->end.d[0];
}
