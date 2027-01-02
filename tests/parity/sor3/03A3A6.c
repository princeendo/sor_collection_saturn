/*
 * @try A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF
 * @mutant 0xFBu => 0xFFu
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(03A3A6) {
    sor3_thing_3a3a6(in->a[0]);
    return true;
}
