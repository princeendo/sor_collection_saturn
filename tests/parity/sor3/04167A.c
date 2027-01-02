/*
 * @mutant object + 0x44u => object + 0x40u
 * @mutant 0x14u => 0x1Cu
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(04167A) {
    (void)ref;
    sor3_scenery_04167A(in->a[0]);
    return true;
}
