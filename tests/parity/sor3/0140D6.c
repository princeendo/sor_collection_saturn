/*
 * @try from 014202 x1
 * @mutant { (void)object; } => { sor3_w8(object + 1u, 0xFFu); }
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(0140D6) {
    sor3_foe_140d6(in->a[0]);
    return true;
}
