/*
 * @try A0+48.l=0..80000/10000 A0+FF.b=0..80/40 A0+F.b=0..1
 * @try A0+48.l=FFFD0000..FFFFFFFF/8000 A0+FF.b=0..80/40
 * @mutant next < most => (int32_t)next < (int32_t)most
 * @mutant : 0u - speed => : speed
 * @mutant << 12 => << 11
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(0279DA) {
    sor3_speed_up(in->a[0]);
    return true;
}
