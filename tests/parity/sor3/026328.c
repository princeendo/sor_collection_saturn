/*
 * @try A0+60.w=E200 FFE20C.w=14..18/2 FFE258.b=DF..E0 A0+58.b=10 A0+38.l=12345
 * @try A0+60.w=E200 FFE20C.w=16 FFE258.b=20 A0+58.b=0 A0+38.l=FFFF8000 A0+E.w=20..21
 * @try A0+60.w=E200 FFE20C.w=8016 FFE258.b=20 A0+58.b=0..10/10
 * @mutant == 0x16u && => == 0x16u ||
 * @mutant 0xFFFE0000u => 0xFFFD0000u
 * @mutant 0x14u); => 0x16u);
 * @mutant sor3_w32(object + 0x38u, 0u); =>
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(026328) {
    sor3_foe_thrown_26328(in->a[0]);
    return true;
}
