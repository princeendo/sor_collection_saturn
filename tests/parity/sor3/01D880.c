/*
 * Callers read: $01CCD8, the kind's handler, nothing.
 * @try A0+74.w=E200 FFE200.w=0..1 FFE270.w=0..7
 * @mutant == 0u) sor3_object_end => == 1u) sor3_object_end
 * @mutant 2u * sor3_r16 => sor3_r16
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01D880) {
    sor3_part_held_1d880(in->a[0]);
    return true;
}
