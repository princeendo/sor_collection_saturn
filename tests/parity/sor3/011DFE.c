/*
 * @try A0+5B.b=0..3 A0+F.b=0..1 A0+70.w=E700
 * @try A0+5B.b=FF A0+F.b=FE..FF A0+70.w=EB80 FFEB9E.b=0 FFEBDB.b=FF
 * @mutant ? 0x11u => ? 0x12u
 * @mutant 0xFFFF0000u : => 0xFFFE0000u :
 * @mutant (flags & 1u) == 0u => (flags & 2u) == 0u
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(011DFE) {
    sor3_drop_11dfe(in->a[0]);
    return true;
}
