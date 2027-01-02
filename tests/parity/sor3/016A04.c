/*
 * @try A0+B9.b=0..5
 * @mutant step == 5u => step == 4u
 * @mutant & 0xFEu => & 0xFCu
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(016A04) {
    sor3_foe_colours_16a04(in->a[0]);
    return true;
}
