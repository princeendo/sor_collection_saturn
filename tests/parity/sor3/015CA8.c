/*
 * Callers read: $013F86, the kinds' handler, nothing.
 * @try FFF50C.b=0..8 FFF50B.b=0 FFF801.b=55
 * @mutant COLOURS, 2u => COLOURS, 3u
 * @mutant 0xD0u, 8u => 0xD0u, 7u
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(015CA8) {
    sor3_foe_15ca8(in->a[0]);
    return true;
}
