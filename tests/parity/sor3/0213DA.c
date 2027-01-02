/*
 * @returns D0
 * @try D0.l=12345678 D1.w=0..5
 * @try D0.l=80000003 D1.w=0..3
 * @try D0.l=FFFFFFFF D1.w=20
 * @mutant less_one + 1u => less_one
 * @mutant speed >> 2 => speed / 4
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(0213DA) {
    return (uint32_t)sor3_speed_quarters_213da((int32_t)in->d[0], (uint16_t)in->d[1]) == ref->end.d[0];
}
