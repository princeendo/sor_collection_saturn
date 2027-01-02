/*
 * @try A0+4C.l=10000 A0+3C.l=FFFEBBFF..FFFEBC01 A0+72.b=0..2
 * @try A0+4C.l=10001 A0+3C.l=0 A0+72.b=7F..80
 * @try A0+4C.l=10000 A0+3C.l=0 A0+72.b=FE..FF
 * @try A0+4C.l=FFFF0001 A0+3C.l=20000 A0+72.b=0
 * @try A0+4C.l=80000000 A0+3C.l=80000000 A0+72.b=0
 * @mutant times < 2u => times < 3u
 * @mutant >> 1) => >> 2)
 * @mutant (int32_t)(0u - speed) => (0u - speed)
 * @mutant 17u << 10 => 16u << 10
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(012014) {
    sor3_bounce_12014(in->a[0]);
    return true;
}
