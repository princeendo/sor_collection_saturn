/*
 * Its caller reads the Z flag: of how many players it reaches, whether there is one.
 * @returns Z
 * @try A0+40.w=100 FFF710.w=80 FFDF00.w=57..58 FFDF40.w=100 A0+20.w=100 A0+22.w=120 A0+24.w=100 A0+26.w=120 FFDF28.w=100 FFDF2A.w=120 FFDF2C.w=100 FFDF2E.w=120 FFE000.w=58
 * @try A0+40.w=100 FFF710.w=80 FFDF00.w=0 FFDF40.w=100 A0+20.w=0..1 A0+22.w=120 A0+24.w=100 A0+26.w=120 FFDF28.w=100 FFDF2A.w=120 FFDF2C.w=100 FFDF2E.w=120 FFE000.w=58
 * @try A0+40.w=100 FFF710.w=80 FFDF00.w=2 FFDF40.w=100 A0+20.w=100 A0+22.w=120 A0+24.w=100 A0+26.w=120 FFDF28.w=E0 FFDF2A.w=FF..101 FFDF2C.w=100 FFDF2E.w=120 FFE000.w=58
 * @try A0+40.w=100 FFF710.w=80 FFDF00.w=2 FFDF40.w=100 A0+20.w=100 A0+22.w=120 A0+24.w=100 A0+26.w=120 FFDF28.w=11F..121 FFDF2A.w=130 FFDF2C.w=100 FFDF2E.w=120 FFE000.w=58
 * @try A0+40.w=100 FFF710.w=80 FFDF00.w=2 FFDF40.w=100 A0+20.w=100 A0+22.w=120 A0+24.w=100 A0+26.w=120 FFDF28.w=100 FFDF2A.w=120 FFDF2C.w=E0 FFDF2E.w=FF..101 FFE000.w=58
 * @try A0+40.w=100 FFF710.w=80 FFDF00.w=2 FFDF40.w=100 A0+20.w=100 A0+22.w=120 A0+24.w=100 A0+26.w=120 FFDF28.w=100 FFDF2A.w=120 FFDF2C.w=11F..121 FFDF2E.w=130 FFE000.w=58
 * @try A0+40.w=100..101 FFF710.w=100 FFDF00.w=2 FFDF40.w=F8..249/151 A0+20.w=100 A0+22.w=120 A0+24.w=100 A0+26.w=120 FFDF28.w=100 FFDF2A.w=120 FFDF2C.w=100 FFDF2E.w=120 FFE000.w=58
 * @try A0+40.w=100 FFF710.w=80 FFDF00.w=58 FFE040.w=100 A0+20.w=100 A0+22.w=120 A0+24.w=100 A0+26.w=120 FFE028.w=100 FFE02A.w=120 FFE02C.w=100 FFE02E.w=120 FFE000.w=2
 * @mutant >= 0x58u => > 0x58u
 * @mutant left != 0u && =>
 * @mutant player <= 0xFFE000u => player < 0xFFE000u
 * @mutant player + 0x2Eu => player + 0x2Cu
 * @mutant object + 0x26u => object + 0x24u
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(025602) {
    return sor3_blow_reaches_player_25602(in->a[0]) != sor3_flag(ref, 'Z');
}
