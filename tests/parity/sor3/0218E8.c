/*
 * @try A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF A0+44.w=FFF9 A0+3C.w=7
 * @mutant 0x0Eu, 8u => 0x0Eu, 7u
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(0218E8) {
    sor3_burst_218e8(in->a[0]);
    return true;
}
