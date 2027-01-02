/*
 * @try A0+1E.b=0..1 A0+DE.b=0..8/8 A0+58.b=0..FF/FF A0+6F.b=0..FF/FF
 * @try A0+1E.b=FE..FF A0+DE.b=F7..F8 A0+E.w=FFFE..FFFF
 * @mutant 8u) != 0u => 8u) == 0u
 * @mutant 0xEFu => 0xCFu
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02A2FA) {
    sor3_foe_up_2a2fa(in->a[0]);
    return true;
}
