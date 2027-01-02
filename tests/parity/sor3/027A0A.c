/*
 * @try A0+1E.b=0..1 A0+DE.b=0 A0+E.w=20..21
 * @try A0+1E.b=FE..FF
 * @mutant & 1u) == 0u => & 2u) == 0u
 * @mutant 0x0Eu); => 0x0Cu);
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(027A0A) {
    sor3_foe_runs_27a0a(in->a[0]);
    return true;
}
