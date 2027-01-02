/*
 * @mutant { (void)object; } => { sor3_w8(object + 1u, 0xFFu); }
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(011DFC) {
    sor3_thing_11dfc(in->a[0]);
    return true;
}
