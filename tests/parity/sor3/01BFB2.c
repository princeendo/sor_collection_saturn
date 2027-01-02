/*
 * @try A0+CC.w=E300 A0+C5.b=FF FFE3C5.b=FF A0+BA.b=FF FFE3BA.b=FF FFE3CE.w=E..10 FFE3D0.w=5
 * @try A0+CC.w=E300 FFE3CE.w=8000
 * @mutant pair_part(object); => sor3_r16_address(object + 0xCCu);
 * @mutant < 0x0Fu => < 0x10u
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01BFB2) {
    (void)ref;
    sor3_pair_part(in->a[0]);
    return true;
}
