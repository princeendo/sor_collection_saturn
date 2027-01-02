/*
 * @try A0+CE.w=0..4 A0+DE.b=FF A0+58.b=0..FF/FF A0+E.w=FFFE..FFFF
 * @try A0+CE.w=8002
 * @try A0+DF.b=0..7
 * @try A0+DF.b=7F..80
 * @mutant 6u); => 5u);
 * @mutant 0x54u : 0u => 0x56u : 0u
 * @mutant way == 1u ? 2u => way == 1u ? 4u
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02D3F4) {
    sor3_foe_start_2d3f4(in->a[0]);
    return true;
}
