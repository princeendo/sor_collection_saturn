/*
 * @returns A1
 * @try A0+CC.w=E300 A0+C5.b=FF FFE3C5.b=FF A0+BA.b=FF FFE3BA.b=FF FFE3CE.w=E..10 FFE3D0.w=5
 * @mutant pair_part(object); => sor3_r16_address(object + 0xCCu);
 * @mutant 0xCEu, 0u); => 0xCEu, 1u);
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01BF8C) {
    return sor3_pair_end(in->a[0]) == ref->end.a[1];
}
