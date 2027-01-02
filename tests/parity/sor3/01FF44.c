/*
 * @try A0+DF.b=0..B
 * @try A0+DF.b=7F..80
 * @mutant which > 9u ? 9u => which > 8u ? 8u
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(01FF44) {
    sor3_foe_strength_1ff44(in->a[0]);
    return true;
}
