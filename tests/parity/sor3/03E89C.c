/*
 * @mutant 0x16u => 0x14u
 * @mutant 0x7Cu => 0x7Au
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03E89C) {
    (void)ref;
    sor3_scenery_03E89C(in->a[2]);
    return true;
}
