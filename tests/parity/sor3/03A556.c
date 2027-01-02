/*
 * @try A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF
 * @try A0+58.b=0..FF/FF A0+5B.b=0..FF/FF
 * @mutant hide(object); =>
 * @mutant 0x94u => 0x95u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(03A556) {
    sor3_thing_3a556(in->a[0]);
    return true;
}
