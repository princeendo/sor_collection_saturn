/*
 * No result. Its one caller, $013F86 (Japan $014DD8), calls $017E00 and then $001C44 after any
 * state's routine; this row changes D0 only, and both write D0 before they read it.
 * @try from 014202 A0+1E.b=0..1 A0+16.w=0..2 A0+18.w=1..5
 * @try from 014202 A0+1E.b=FF A0+E.w=FFFE..FFFF
 * @try from 014202 A0+1E.b=FE A0+16.w=101..8001/7F00 A0+18.w=2
 * @mutant | 0x64u => | 0x65u
 * @mutant != 1u => != 2u
 * @mutant 2u * sor3_r16 => 1u * sor3_r16
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(014D14) {
    sor3_foe_shake_14d14(in->a[0]);
    return true;
}
