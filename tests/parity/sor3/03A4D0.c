/*
 * @try A2+1E.b=0..FF/FF A2+5A.b=0..FF/FF
 * @mutant 0x1E0u => 0x1C0u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(03A4D0) {
    sor3_thing_3a4d0(in->a[2]);
    return true;
}
