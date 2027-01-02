/*
 * Callers read: $011926, which sets A0 and A1 anew; of its own callers $04AA0C alone comes to code that
 * changes D1 before it sets it ($04C720, from $04B068 and $04B1A8), and that result is not used.
 * @try A0.l=FFFF88E0 A1.l=FFFFFF2A FFFF2A.b=2..4 FFFF2C.w=7226 FFFF2E.w=1000 FF88E0.w=0
 * @try A0.l=FFFF88E0 A1.l=FFFFFF24 FFFF24.b=3 FFFF26.w=? FFFF28.w=? FF88E0.w=? x8
 * @mutant pad + 2u => pad + 4u
 * @mutant to + 1u, => to,
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(011938) {
    sor3_pad_11938(in->a[0], in->a[1]);
    return true;
}
