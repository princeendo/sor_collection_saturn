/*
 * Callers read: the carry, and A3 without it.
 * @returns C A3
 * @try FFE100.w=2 FFE10C.w=E FFE140.w=100 FFF710.w=80 FFE200.w=2 FFE20C.w=E FFE240.w=110 FFE144.w=2C0 FFE244.w=C0 A0+40.w=F0..120/8 A0+44.w=C0 D0.w=E
 * @try FFE100.w=0..1 FFE10C.w=E FFE140.w=100 FFF710.w=80 FFE200.w=0 FFE300.w=0 FFE400.w=0 FFE500.w=0 FFE600.w=2 FFE60C.w=C..E/2 FFE640.w=100 D0.w=E
 * @try FFE100.w=2 FFE10C.w=E FFE140.w=100 FFE144.w=C0 FFF710.w=100..101 A0+40.w=8100 A0+44.w=8000 D0.w=E
 * @try FFE100.w=2 FFE10C.w=E FFE140.w=100 FFE144.w=C0 FFF710.w=80 A0+40.w=101 A0+44.w=C0 D0.w=E FFE200.w=0 FFE300.w=2 FFE30C.w=E FFE340.w=102 FFE344.w=C0
 * @try FFE100.w=2 FFE10C.w=E FFE140.w=100 FFE144.w=C0 FFF710.w=80 A0+40.w=101 A0+44.w=C1 D0.w=800E
 * @mutant apart < least => apart <= least
 * @mutant & 0x1FFu => & 0x3FFu
 * @mutant foe < 0xFFFFE700u => foe < 0xFFFFE600u
 * @mutant (uint16_t)foe == (uint16_t)object || =>
 * @mutant sor3_out_of_view_22fe0(foe) => sor3_out_of_view_22fe0(object)
 * @mutant i < 24u => i < 20u
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(028DE0) {
    const uint32_t foe = sor3_nearest_of_28de0(in->a[0], (uint16_t)in->d[0]);
    return (foe == 0u) == sor3_flag(ref, 'C') && (foe == 0u || foe == ref->end.a[3]);
}
