/*
 * @try A0+68.w=0..2 A0+1E.b=0..FF/FF
 * @try A0+68.w=8000..8001
 * @mutant ^ 0x10u => | 0x10u
 * @mutant left != 0u => left > 1u
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(0121F4) {
    sor3_thing_blink_121f4(in->a[0]);
    return true;
}
