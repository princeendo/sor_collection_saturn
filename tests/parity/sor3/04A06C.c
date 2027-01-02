/*
 * @try FFA910.l=7BFFF..7C000 D2.l=4000 FFA914.w=0..3
 * @try FFA910.l=7C000 D2.l=4000 FFA914.w=0..1F
 * @try FFA910.l=FFFFC000 D2.l=4000 FFA914.w=0..7
 * @try FFA910.l=0 D2.l=80000 FFA914.w=20..3F
 * @mutant & 8u => & 4u
 * @mutant == 2u => == 1u
 * @mutant != second => == second
 * @mutant TEXT_TICK, 0xFFu => TEXT_TICK, 1u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(04A06C) {
    (void)ref;
    sor3_text_clock_04A06C(in->d[2]);
    return true;
}
