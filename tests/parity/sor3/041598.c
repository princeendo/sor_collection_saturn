/*
 * @try A2+38.w=? A2+3C.w=FFDF..FFE1
 * @mutant + 0x20u) => + 0x1Fu)
 * @mutant 6u << 12 => 5u << 12
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(041598) {
    (void)ref;
    sor3_scenery_041598(in->a[1], in->a[2]);
    return true;
}
