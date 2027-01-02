/*
 * @try A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF FF88A8.l=?
 * @mutant + 0x36u => + 0x35u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(038AA8) {
    sor3_thing_38aa8(in->a[0]);
    return true;
}
