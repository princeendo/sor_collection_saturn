/*
 * @returns D4
 * @try A0+D2.w=0..F A0+D6.w=35
 * @try A0+D2.w=FFF0..FFFF A0+D6.w=8001
 * @mutant n - 1 => n
 * @mutant n + 1 => n
 * @mutant & 15u => & 31u
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(021AFA) {
    return sor3_steer_21afa(in->a[0]) == ref->end.d[4];
}
