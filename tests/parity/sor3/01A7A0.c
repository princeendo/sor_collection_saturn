/*
 * @try A0+C.w=3A..3C A0+DF.b=0..7 A0+E.w=35..36
 * @try A0+DF.b=FF A0+C.w=13C
 * @try A0+C.w=3C A0+1E.b=0..80/80 A0+C5.b=0 A0+58.b=FF
 * @try A0+C.w=3A A0+1E.b=0..80/80 A0+C5.b=0 A0+DE.b=0
 * @try FFE10C.w=0 FFE20C.w=0 FFE30C.w=0 FFE40C.w=0 FFE50C.w=0 FFE60C.w=0 A0+C.w=3C
 * @try FFE10C.w=0 FFE20C.w=0 FFE30C.w=0 FFE40C.w=0 FFE50C.w=0 FFE60C.w=0 FFE60C.w=3A A0+C.w=3C
 * @try FFE10C.w=0 FFE20C.w=0 FFE30C.w=0 FFE40C.w=0 FFE50C.w=0 FFE60C.w=0 FFE50C.w=3A A0+C.w=3C
 * @try FFE10C.w=0 FFE20C.w=0 FFE30C.w=0 FFE40C.w=0 FFE50C.w=0 FFE60C.w=0 FFE40C.w=3A FFE50C.w=3A A0+C.w=3C
 * @try FFF800.l=FFFFFFFF FFF804.l=FFFFFFFF A0+CA.l=FFFFFFFF
 * @mutant != 0x3Cu => != 0x3Au
 * @mutant 0xFFE200u => 0xFFE300u
 * @mutant < 0xFFE600u => < 0xFFE500u
 * @mutant 0xFAu => 0xFCu
 */
#include "sor3_b011.h"
#include "sor3_spec.h"

SOR3_SPEC(01A7A0) {
    (void)ref;
    sor3_foe_1a7a0(in->a[0]);
    return true;
}
