/*
 * @try A0+7E.w=0..2 FFF608.b=0..1 A0+1E.b=0..10/10 A0+E.w=FFFE..FFFF
 * @try A0+7E.w=8000..8001 FFF608.b=FE..FF A0+58.b=FF A0+C.w=FFFF
 * @mutant 1u) == 0u => 3u) == 0u
 * @mutant ^ 0x10u => | 0x10u
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02D0EE) {
    sor3_foe_fades_2d0ee(in->a[0]);
    return true;
}
