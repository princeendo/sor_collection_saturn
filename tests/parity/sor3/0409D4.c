/*
 * @mutant 0x38u, 0x78u => 0x38u, 0x77u
 * @mutant 0x1Cu => 0x14u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(0409D4) {
    (void)ref;
    sor3_scenery_0409D4(in->a[0]);
    return true;
}
