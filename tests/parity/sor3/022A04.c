/*
 * Callers read: D2 and D3 in row $030582, which comes here at $030616 by $0229FC.
 * The C's loud stop for the way that the original never ends cannot be shown by a @try.
 * @returns D0 D1 D2 D3
 * @try A0+40.l=1000000 A0+44.l=C00000 D4.l=E01234..1201234/80000 D5.l=C18000 D1.w=0..1
 * @try A0+40.l=1000000 A0+44.l=C00000 D4.l=F40100 D5.l=C00000 D1.w=0..1
 * @try A0+40.l=1000000 A0+44.l=C00000 D4.l=1000100 D5.l=A00000..E00000/100000 D1.w=FFFE..FFFF
 * @try A0+40.l=1000000 A0+44.l=C00000 D4.l=F40000..10C0000/180000 D5.l=C00000 D1.w=0..1
 * @try A0+40.l=1000000 A0+44.l=C00000 D4.l=F40000 D5.l=40C00100 D1.w=0
 * @try A0+40.l=1000000 A0+44.l=C00000 D4.l=F35555 D5.l=C0AAAB..C0AAAD D1.w=0
 * @try A0+40.l=1000000 A0+44.l=C00000 D4.l=2F40400 D5.l=C00000 D1.w=0
 * @mutant 12u << 16 => 13u << 16
 * @mutant 1u << 16) == 0u) => 1u << 15) == 0u)
 * @mutant 0xFFF40000u => 0xFFF30000u
 * @mutant side + down == 0 => side == 0
 * @mutant bare[0] = wide; => bare[0] = a;
 * @mutant bare[1] = high; => bare[1] = b;
 * @mutant bare[0] = wide; => bare[0] = (int32_t)a < 0 ? 0u - a : a;
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(022A04) {
    uint32_t bare[2];
    sor3_aim_22a04(in->a[0], (uint16_t)in->d[1], in->d[4], in->d[5], bare);
    return sor3_r32(in->a[0] + 0x48u) == ref->end.d[0] && sor3_r32(in->a[0] + 0x4Cu) == ref->end.d[1] &&
           bare[0] == ref->end.d[2] && bare[1] == ref->end.d[3];
}
