/*
 * @mutant 0x2Cu => 0x2Du
 * @mutant 0x14u => 0x1Cu
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(0413AA) {
    (void)ref;
    sor3_scenery_0413AA(in->a[0]);
    return true;
}
