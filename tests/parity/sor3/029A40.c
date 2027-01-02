/*
 * @mutant { (void)object; } => { sor3_w8(object + 1u, 0xFFu); }
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(029A40) {
    sor3_part_29a40(in->a[0]);
    return true;
}
