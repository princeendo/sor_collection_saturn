/*
 * Callers read: $01E666, nothing of it. The upper half of D0 goes on to $022F9A and $022FD6, which
 * calculate with the word.
 * @try A0+9A.w=0..1 A0+9C.b=FE..FF A0+DF.b=0..7
 * @try A0+9A.w=8000..8001 A0+9C.b=0..1
 * @mutant 0x9Au, 0x100u => 0x9Au, 0x101u
 * @mutant time << 4 => time << 3
 * @mutant ^ 1u) => ^ 3u)
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01E624) {
    sor3_foe_1e624(in->a[0]);
    return true;
}
