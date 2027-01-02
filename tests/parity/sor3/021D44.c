/*
 * Callers read: the carry, and D0 only without it.
 * @returns D0.w C
 * @try A0+D8.l=FFFFE000 FFE000.w=2 A0+40.w=100 A0+44.w=100 FFE044.w=100 FFE040.w=C0..140/80 D0.w=3C..44 A0+F3.b=FF
 * @try A0+D8.l=FFFFE000 FFE000.w=2 A0+40.w=100 A0+44.w=100 FFE044.w=E0 FFE040.w=E0..120/40 D0.w=3F..41 A0+F3.b=10
 * @try A0+D8.l=FFFFE000 FFE000.w=2 A0+40.w=100 A0+44.w=100 FFE044.w=100 FFE040.w=F0 D0.w=8010..8011
 * @try A0+D8.l=FFFFE000 FFE000.w=57..58 A0+F3.b=80
 * @try A0+D8.l=0 D0.w=0
 * @mutant <= 3u => < 3u
 * @mutant <= 3u => <= 4u
 * @mutant 4u : 12u => 12u : 4u
 * @mutant 0xFFFFu : => 0u :
 * @mutant seen.apart > far => seen.apart > (far & 0x7FFFu)
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(021D44) {
    uint16_t to = 0u;
    const bool there = sor3_keep_apart_21d44(in->a[0], (uint16_t)in->d[0], &to);
    return there != sor3_flag(ref, 'C') && (!there || to == (uint16_t)ref->end.d[0]);
}
