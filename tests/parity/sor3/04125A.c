/*
 * @try FFEC40.w=? FFEC44.w=?
 * @mutant 0xFF20u => 0xFF21u
 * @mutant object, 0u); => object, 1u);
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(04125A) {
    (void)ref;
    sor3_scenery_04125A(in->a[0]);
    return true;
}
