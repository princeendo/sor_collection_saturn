/*
 * Callers read: D0 and D1, in the C +$48 and +$4C; D2 and D3 in row $030582; the upper halves of D4
 * and D5 at $022C7E and $022C84, behind row $026166 and $02622A.
 * @returns D0 D1 D2 D3 D4 D5
 * @try A0+40.l=1000000 A0+44.l=C00000 A2+40.l=E01234..1201234/80000 A2+44.l=C18000 D1.w=0..1
 * @try A0+40.l=1000000 A0+44.l=C00000 A2+40.l=F40100 A2+44.l=A00000..E00000/100000 D1.w=FFFE..FFFF
 * @mutant other + 0x44u => other + 0x40u
 * @mutant other + 0x40u => other + 0x44u
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(0229FC) {
    uint32_t bare[2];
    sor3_aim_at_229fc(in->a[0], (uint16_t)in->d[1], in->a[2], bare);
    return sor3_r32(in->a[2] + 0x40u) == ref->end.d[4] && sor3_r32(in->a[2] + 0x44u) == ref->end.d[5] &&
           sor3_r32(in->a[0] + 0x48u) == ref->end.d[0] && sor3_r32(in->a[0] + 0x4Cu) == ref->end.d[1] &&
           bare[0] == ref->end.d[2] && bare[1] == ref->end.d[3];
}
