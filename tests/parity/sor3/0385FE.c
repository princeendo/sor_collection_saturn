/*
 * @try A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF
 * @mutant 0x14u, 0xB8u => 0x15u, 0xB8u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(0385FE) {
    sor3_thing_385fe(in->a[0]);
    return true;
}
