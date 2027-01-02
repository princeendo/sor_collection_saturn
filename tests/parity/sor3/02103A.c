/*
 * @returns C D1.w
 * @try A0+40.w=100 D4.w=EF..111 A0+44.w=C0 D5.w=C0
 * @try A0+40.w=100 D4.w=100 A0+44.w=C0 D5.w=AF..D1
 * @try A0+40.w=8000 D4.w=0 A0+44.w=C0 D5.w=C0
 * @try A0+40.w=8008 D4.w=7FF9 A0+44.w=8000 D5.w=0..8000/8000
 * @mutant x) >= 0x10u => x) > 0x10u
 * @mutant *way < 0x10u => *way < 0x11u
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(02103A) {
    uint16_t way;
    const bool near = sor3_foe_near_2103a(in->a[0], (uint16_t)in->d[4], (uint16_t)in->d[5], &way);
    return near == sor3_flag(ref, 'C') && way == (uint16_t)ref->end.d[1];
}
