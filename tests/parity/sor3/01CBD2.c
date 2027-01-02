/*
 * Callers read: $01CBC6 (by A6) and through it $01C338, $01C490's way; the row changes only flags,
 * and nobody reads them.
 * @try from 01A7A0 A0+E.w=35..36 A0+0.w=0
 * @mutant 0x16u, 4u => 0x16u, 6u
 * @mutant 0x16u, 4u => 0x14u, 4u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01CBD2) {
    (void)ref;
    sor3_foe_1cbd2(in->a[0]);
    return true;
}
