/*
 * Callers read: $013F86, the kinds' handler, nothing.
 * @try FFF50C.b=0..8 FFF50B.b=0
 * @mutant COLOURS, 2u => COLOURS, 3u
 * @mutant 0x50u => 0x52u
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(015C60) {
    sor3_foe_15c60(in->a[0]);
    return true;
}
