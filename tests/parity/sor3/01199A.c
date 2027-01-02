/*
 * Callers read: $011992, which puts A1 back, and its callers D7: $00FE36, $00EA18, $00EE08 and $00EFB4,
 * as it was before if the pad has not six buttons. $006E96 reads nothing.
 * @returns D7.w
 * @try A0.l=FFFFDF00 FFFF24.b=2..4 FFFF2A.b=0 FFFF26.w=7226 FFFF28.w=1000 D7.l=5555AAAA
 * @try A0.l=FFFFE000 FFFF24.b=0 FFFF2A.b=2..4 FFFF2C.w=4 FFFF2E.w=2020 D7.l=5555AAAA
 * @try A0.l=FFFFE000 FFFF2A.b=3 FFFF2C.w=? FFFF2E.w=? x8
 * @mutant ? PAD_1 : PAD_2 => ? PAD_1 : PAD_1
 * @mutant << 8 | => |
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(01199A) {
    return sor3_pad_1199a(in->a[0], (uint16_t)in->d[7]) == (uint16_t)ref->end.d[7];
}
