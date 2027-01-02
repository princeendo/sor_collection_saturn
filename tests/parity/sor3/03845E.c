/*
 * @try A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF
 * @mutant 0xB0u => 0xB1u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(03845E) {
    sor3_thing_3845e(in->a[0]);
    return true;
}
