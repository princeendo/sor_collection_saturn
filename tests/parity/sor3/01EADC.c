/*
 * @try A0+FC.w=20 A0+FE.w=40 A0+3C.w=FFDF..FFE1 A0+90.l=FFFF0000
 * @try A0+FC.w=20 A0+FE.w=40 A0+3C.w=FFBF..FFC1 A0+90.l=10000
 * @try A0+FC.w=20 A0+FE.w=40 A0+3C.w=FFD0 A0+90.l=1E84..1E86
 * @try A0+FC.w=20 A0+FE.w=40 A0+3C.w=FFD0 A0+90.l=3E84..3E86
 * @try A0+FC.w=20 A0+FE.w=40 A0+3C.w=FFD0 A0+90.l=FFFFDFFF..FFFFE001
 * @try A0+FC.w=20 A0+FE.w=40 A0+3C.w=FFD0 A0+90.l=FFFFFFFF
 * @try A0+FC.w=20 A0+FE.w=40 A0+3C.w=FFD0 A0+90.l=0..80000000/8000000
 * @try A0+FC.w=0 A0+FE.w=40 A0+3C.l=FFFFF000 A0+90.l=FFF..1001
 * @try A0+FC.w=0 A0+FE.w=40 A0+3C.l=FFFF0000 A0+90.l=20000
 * @try A0+FC.w=8000..8001 A0+FE.w=7FFF..8001 A0+3C.w=7FFF..8001
 * @mutant height > (int16_t) => height >= (int16_t)
 * @mutant height < (int16_t) => height <= (int16_t)
 * @mutant 7813u => 7812u
 * @mutant speed <= 0x2000u => speed < 0x2000u
 * @mutant ? next : 0u => ? next : 1u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01EADC) {
    (void)ref;
    sor3_foe_hover(in->a[0]);
    return true;
}
