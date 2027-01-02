/*
 * @mutant 0x73u => 0x72u
 * @mutant 0x1Cu => 0x14u
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03DEDA) {
    (void)ref;
    sor3_scenery_03DEDA(in->a[0]);
    return true;
}
