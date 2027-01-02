/*
 * Callers read: nothing but the D0 that it began with; D1 and D5 are loaded again by the byte or masked where the unpackers read them.
 * @returns D0
 * @try D0.l=1..7
 * @try D0.l=0 D0.w=100..700/100
 * @try D0.l=2000000..3000000/1000000
 * @try D0.l=6050403
 * @try D0.l=10000
 * @mutant ids != 0u => ids > 0xFFu
 * @mutant 12u * (id - 1u) => 12u * id
 * @mutant map + 10 => map + 8
 * @mutant map + 8) => map + 10)
 * @mutant ids >>= 8 => ids >>= 16
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(0011C8) {
    sor3_maps_0011c8(in->d[0]);
    return ref->end.d[0] == in->d[0];
}
