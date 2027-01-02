/*
 * Callers read: the two words; D1 at $0184CA in row $018146 if $0219F4 found nobody at $0184C4.
 * @returns D1.w
 * @try A0+D4.w=0..1 D1.w=0..3 A2+44.w=C0 A2+40.w=123
 * @try A0+D4.w=8000 D1.w=FFFE..FFFF A2+44.w=80..100/10
 * @try A0+D4.w=0 D1.w=0..1 A2+44.w=8000
 * @mutant 0xFFD0u => 0xFFD1u
 * @mutant : 0x30u => : 0x31u
 * @mutant == 0u); => != 0u);
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(021E06) {
    uint16_t way = (uint16_t)in->d[1];
    sor3_mark_beside_21e06(in->a[0], in->a[2], &way);
    return way == (uint16_t)ref->end.d[1];
}
