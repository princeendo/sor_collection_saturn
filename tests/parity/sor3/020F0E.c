/*
 * $FFE700 to $FFE980 are the six slots: the last try has all in use, or all but the last.
 * @try A0+99.b=0..1 A0+95.b=0..3 A0+98.b=0
 * @try A0+99.b=80..81 A0+95.b=7F..80 A0+98.b=3..5
 * @try A0+99.b=0 A0+95.b=FF A0+98.b=0..2
 * @try A0+99.b=0 A0+98.b=7F..80
 * @try A0+99.b=0 A0+98.b=FF A0+44.l=12345678
 * @try A0+99.b=0 FFE700.w=1 FFE780.w=1 FFE800.w=1 FFE880.w=1 FFE900.w=1 FFE980.w=0..1
 * @mutant 4u : 10u => 4u : 11u
 * @mutant next < 5u => next <= 5u
 * @mutant 0x1Cu => 0x1Du
 * @mutant 0x35Au => 0x35Bu
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(020F0E) {
    sor3_bombs_drop_20f0e(in->a[0]);
    return true;
}
