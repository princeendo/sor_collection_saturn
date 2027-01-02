/*
 * @try A0+40.w=100 FFF710.w=8F..91 A0+1E.b=FF
 * @try A0+40.w=100 FFF710.w=17F..181
 * @try A0+40.w=270..271 FFF710.w=100
 * @try A0+40.w=26F FFF710.w=100
 * @mutant < 0x1F0u => <= 0x1F0u
 * @mutant object + 0x1Eu, 0u => object + 0x1Eu, 1u
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(022F82) {
    return sor3_left_behind_22f82(in->a[0]) == sor3_spec_dropped();
}
