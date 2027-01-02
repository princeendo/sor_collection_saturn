/*
 * @try FFEC38.w=? FFEC3C.w=? A1+78.w=? A1+7A.w=? FFEC44.w=FFFE..FFFF
 * @mutant + 1u) => + 2u)
 * @mutant object + 0x78u => object + 0x7Au
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(041478) {
    (void)ref;
    sor3_scenery_041478(in->a[1]);
    return true;
}
