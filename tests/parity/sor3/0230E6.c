/*
 * @try A0+F.b=FE..FF D0.l=12345678 D1.l=87654321 A2+E.w=FFFE..FFFF
 * @try A0+F.b=0..1 D0.l=80000000 D1.l=0 A2+E.w=0..1
 * @mutant right ? 0u - side : side => right ? side : 0u - side
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(0230E6) {
    sor3_part_start_230e6(in->a[0], in->a[2], in->d[0], in->d[1]);
    return true;
}
