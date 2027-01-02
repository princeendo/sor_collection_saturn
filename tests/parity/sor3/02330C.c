/*
 * @try A0+D0.w=0..1 A0+68.w=1..4 A0+1E.b=0..10/10
 * @try A0+D0.w=8001 A0+68.w=1 A0+6C.b=5 FFF60A.b=5
 * @try A0+D0.w=0 A0+C.w=1A..1E/2 A0+68.w=3..5 A0+1E.b=EF
 * @try A0+D0.w=0 A0+68.w=0
 * @mutant left & 0x8000u) == 0u => left & 0x8000u) == 0u || left == 0xFFFFu
 * @mutant frames & 2u => frames & 4u
 * @mutant != 0x1Cu => != 0x1Eu
 * @mutant sor3_w8(0xFFF60Au, 0u); =>
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(02330C) {
    sor3_foe_lies_dead_2330c(in->a[0]);
    return true;
}
