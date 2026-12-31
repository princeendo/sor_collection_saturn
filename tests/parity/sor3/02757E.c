/*
 * @try A0+1E.b=0..1 A0+58.b=? A0+DE.b=? A0+E.w=? x4
 * @mutant sor3_w16(object + 0xCEu, 0u); =>
 * @mutant sor3_w16(object + 0xD0u, 0u); =>
 * @mutant ^ 1u); => );
 * @mutant & 0x7Fu =>
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(02757E) {
    sor3_foe_turn(in->a[0]);
    return true;
}
