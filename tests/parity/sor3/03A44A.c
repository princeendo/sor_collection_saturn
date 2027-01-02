/*
 * @try A2+1E.b=0..FF/FF A2+5A.b=0..FF/FF
 * @mutant 0xA4u, 6u => 0xA4u, 4u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(03A44A) {
    sor3_thing_3a44a(in->a[2]);
    return true;
}
