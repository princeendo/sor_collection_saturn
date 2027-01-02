/*
 * @mutant 0x14u => 0x1Cu
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(0404B4) {
    (void)ref;
    sor3_scenery_0404B4(in->a[2]);
    return true;
}
