/*
 * @try A0+D2.w=0..F A0+D6.w=10
 * @try A0+D2.w=1 A0+D6.w=8001 FFFF00.l=?
 * @try A0+D2.w=FFF9 A0+D6.w=20 FFFF00.l=? x8
 * @mutant 3u << 12 => 4u << 12
 * @mutant >> 4) => >> 5)
 * @mutant & 7u => & 3u
 * @mutant 10u : 9u => 9u : 10u
 * @mutant way > 0 ? => way < 0 ?
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(0295B8) {
    sor3_foe_darts_295b8(in->a[0]);
    return true;
}
