/*
 * Callers read: $01CCD8, the kind's handler, nothing.
 * @try A0+68.w=0..1
 * @try A0+68.w=8000..8001
 * @mutant 0x68u) => 0x6Au)
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01DBEC) {
    sor3_object_time_1dbec(in->a[0]);
    return true;
}
