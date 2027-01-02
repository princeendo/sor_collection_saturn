/*
 * No guard for an empty +$60, as in the original.
 * @try A0+60.w=E200 A0+68.b=0..1 FFE20E.w=0..5
 * @try A0+60.w=E200 A0+68.b=0..1 FFE20E.w=50..53
 * @try A0+60.w=E200 A0+68.b=FE..FF FFE20E.w=2..3 A0+1E.b=FF FFE23C.l=0
 * @try A0+60.w=E200 A0+68.b=0 FFE20E.w=2..3 A0+1E.b=0 FFE244.l=FFFF8000
 * @mutant ^ 1u => ^ 3u
 * @mutant + (1u << 16) =>
 * @mutant - (1u << 16) =>
 * @mutant & 0xEFu => & 0xFFu
 * @mutant | mine => + mine
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(020D04) {
    sor3_double_20d04(in->a[0]);
    return true;
}
