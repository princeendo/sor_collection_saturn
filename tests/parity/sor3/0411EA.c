/*
 * @try FFEC40.w=? FFEC44.w=7F..81
 * @mutant 0x80u => 0x7Fu
 * @mutant 0x78u => 0x77u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(0411EA) {
    (void)ref;
    sor3_scenery_0411EA(in->a[0]);
    return true;
}
