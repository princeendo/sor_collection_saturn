/*
 * @try FF8822.b=0..1 A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF
 * @mutant left ? 0x50u : 0xF0u => left ? 0xF0u : 0x50u
 * @mutant 0x1Au => 0x1Bu
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(0328CE) {
    sor3_go_sign_start(in->a[0]);
    return true;
}
