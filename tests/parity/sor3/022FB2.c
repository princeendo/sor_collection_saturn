/*
 * D0's upper half stays what it was. Row $021606 adds it to a speed's fraction ($021708); the C
 * gives the word only.
 * @returns D0.w
 * @try D0.w=0..3 FFF60E.w=?
 * @try D0.w=100..101 FFF60E.w=C000
 * @try D0.w=FFFF FFF60E.w=FFFF
 * @try D0.w=8000 FFF60E.w=?
 * @mutant >> 16 => >> 15
 * @mutant n == 0u ? 0u : =>
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(022FB2) {
    return sor3_random_below_22fb2((uint16_t)in->d[0]) == (uint16_t)ref->end.d[0];
}
