/*
 * Callers read: $01CCD8. The row changes no register and no flag.
 * No route ran it.
 * @try from 01BCD2 x1
 * @mutant { (void)object; } => { sor3_w8(object + 1u, 0xFFu); }
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01D910) {
    sor3_foe_1d910(in->a[0]);
    return true;
}
