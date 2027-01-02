/*
 * @try A0+D0.w=0..2 A0+D4.w=1234 FFF880.b=0
 * @try A0+D0.w=8000..8001
 * @mutant & 0x8000u) == 0u => & 0x8000u) != 0u
 * @mutant 0xFFF880, 1u => 0xFFF880, 2u
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(015792) {
    sor3_foe_15792(in->a[0]);
    return true;
}
