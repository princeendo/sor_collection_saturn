/*
 * @try D0.b=? A3+0.b=? x4
 * @mutant held & (uint8_t)(held ^ => (uint8_t)(held ^
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(000EE4) {
    return sor3_pad_put(in->a[3], (uint8_t)in->d[0]) == (uint8_t)ref->end.d[0];
}
