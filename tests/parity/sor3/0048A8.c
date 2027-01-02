/*
 * @returns A1
 * @try A0+1E.b=0..FF/FF A0+58.b=FF A0+5A.b=0..7F/7F
 * @mutant & 0x7Bu => & 0x7Fu
 * @mutant 0x6C, 0x6A => 0x6A, 0x6C
 * @mutant 0x58u) & 0x7Fu => 0x58u) & 0x7Eu
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(0048A8) {
    return sor3_letter_start(in->a[0], in->a[1]) == ref->end.a[1];
}
