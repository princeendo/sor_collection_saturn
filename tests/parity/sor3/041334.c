/*
 * @try FFEC3C.w=FFD7..FFD9 FFEC44.w=?
 * @mutant 0x28u => 0x27u
 * @mutant 0xFFF4u => 0xFFF0u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(041334) {
    (void)ref;
    sor3_scenery_041334(in->a[1]);
    return true;
}
