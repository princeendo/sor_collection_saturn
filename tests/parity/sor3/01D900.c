/*
 * Callers read: $01CCD8, the kind's handler, nothing. No Japanese route ran it.
 * @try from 01D574 A0+1E.b=FE..FF
 * @mutant & 1u) != 0u) sor3_object_end_21572 => & 3u) != 0u) sor3_object_end_21572
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01D900) {
    sor3_object_last_frame(in->a[0]);
    return true;
}
