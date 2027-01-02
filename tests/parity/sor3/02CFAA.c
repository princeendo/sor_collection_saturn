/*
 * @try A0+5A.b=FF A0+DE.b=FF A0+A.b=FF A0+E.w=FFFE..FFFF
 * @mutant 0x66u => 0x64u
 * @mutant 0x0Au, 0x80u => 0x0Au, 0xA0u
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02CFAA) {
    sor3_foe_seen_again_2cfaa(in->a[0]);
    return true;
}
