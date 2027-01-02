/*
 * D0's upper half stays what it was; callers use the word.
 * @returns D0.w
 * @try D0.w=0..3 FFF60E.w=?
 * @try D0.w=100 FFF60E.w=1234
 * @try D0.w=FFFF FFF60E.w=FFFF
 * @try D0.w=180..182 FFF60E.w=C000
 * @mutant >> 16 => >> 15
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(022F9A) {
    return sor3_random_below_22f9a((uint8_t)in->d[0]) == (uint16_t)ref->end.d[0];
}
