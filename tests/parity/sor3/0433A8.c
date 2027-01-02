/*
 * @mutant 0xFF8815, 2u => 0xFF8815, 1u
 * @mutant 5u << 16 => 4u << 16
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(0433A8) {
    (void)ref;
    sor3_scenery_0433A8(in->a[0]);
    return true;
}
