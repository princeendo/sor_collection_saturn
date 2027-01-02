/*
 * @returns D5
 * @try FFA902.w=0..27/9 FFA900.w=0..27/9
 * @try FFA902.w=FFFF FFA900.w=8001
 * @mutant 0x180u => 0x100u
 * @mutant 0xC40Au => 0xC40Cu
 * @mutant at >> 14 => at >> 15
 * @mutant 0x3FFFu => 0x1FFFu
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(04A0D4) {
    (void)in;
    return sor3_text_place_04A0D4(0x100u) == ref->end.d[5];
}
