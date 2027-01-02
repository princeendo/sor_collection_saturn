/*
 * Callers read: $011722, which then clears three fields of A3 and sets the carry. No route ran it.
 * @try from 00E080 A0+8A.w=0..1
 * @try from 00E080 A0+8A.w=FFFF
 * @mutant 0x400348u => 0x400347u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(0118A2) {
    sor3_life_118a2(in->a[0]);
    return true;
}
