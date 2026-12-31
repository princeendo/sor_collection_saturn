/*
 * @mutant { (void)object; } => { sor3_w8(object + 1u, 0xFFu); }
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(0268F8) {
    sor3_foe_268f8(in->a[0]);
    return true;
}
