/*
 * @try FF8825.b=0..8 D6.w=0..1
 * @mutant tiles + 1u => tiles
 * @mutant & ~mask => & mask
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(03389E) {
    sor3_tiles_dissolve(in->a[1], in->a[2], (uint16_t)in->d[6]);
    return true;
}
