/*
 * @mutant 0x5Au, 0x20u => 0x5Au, 0x10u
 * @mutant 0x104u => 0x105u
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03E99C) {
    (void)ref;
    sor3_scenery_03E99C(in->a[1]);
    return true;
}
