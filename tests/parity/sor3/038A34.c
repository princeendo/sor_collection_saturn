/*
 * @try A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF A0+58.b=0..FF/FF
 * @mutant 0xFF80u => 0xFF81u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(038A34) {
    sor3_thing_38a34(in->a[0]);
    return true;
}
