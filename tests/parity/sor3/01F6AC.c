/*
 * Callers read: $01E280, the kind's handler, nothing.
 * @try A0+D0.w=0..2 A0+E.w=FFFE..FFFF A0+58.b=0 A0+DE.b=FF A0+DF.b=8..A
 * @mutant object + 0xD0u) != 0u => object + 0xD0u) == 0xFFFFu
 * @mutant 0xDEu, 1u => 0xDEu, 2u
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01F6AC) {
    sor3_foe_1f6ac(in->a[0]);
    return true;
}
