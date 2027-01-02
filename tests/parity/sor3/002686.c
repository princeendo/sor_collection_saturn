/*
 * @returns D0
 * @try A2+0.w=59..5B A1+0.b=7F..80 D0.l=0..1
 * @try A2+0.w=8059 A1+0.b=FF D0.l=1234
 * @mutant < 0x5Au => <= 0x5Au
 * @mutant & 0x80u => & 0x40u
 */
#include "sor3_b003.h"
#include "sor3_spec.h"

SOR3_SPEC(002686) {
    return (sor3_pause_asked(in->a[1], in->a[2]) ? 1u : in->d[0]) == ref->end.d[0];
}
