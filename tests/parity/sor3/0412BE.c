/*
 * @try FFEC3C.w=57..59 FFEC44.w=?
 * @mutant 0x58u => 0x57u
 * @mutant 0xFFF8u => 0xFFF0u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(0412BE) {
    (void)ref;
    sor3_scenery_0412BE(in->a[0]);
    return true;
}
