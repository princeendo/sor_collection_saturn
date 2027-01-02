/*
 * Callers read: $013F86, the kinds' handler, nothing.
 * @try A0+D0.w=0..1 A0+CD.b=1..3 A0+DE.b=0 A0+1E.b=FF A0+5A.b=0 A0+E.w=FFFF
 * @try A0+D0.w=8000..8001 A0+CD.b=2 FFDFFD.b=5 FFE0FD.b=6
 * @mutant == 2u => != 2u
 * @mutant 1u << 14 => 1u << 15
 * @mutant 6u << 16 => 5u << 16
 * @mutant 0x1Eu, 0x22u => 0x1Eu, 0x20u
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(015E5A) {
    sor3_foe_15e5a(in->a[0]);
    return true;
}
