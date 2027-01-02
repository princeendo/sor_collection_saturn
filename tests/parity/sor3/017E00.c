/*
 * @try A0+E.w=0..6F
 * @try A0+0.w=76 A0+E.w=0..18/18
 * @try A0+C.w=9E A0+E.w=0..18/18
 * @try A0+1E.b=0..80/80 A0+E.w=0..4/4 A0+A.w=5FFF
 * @mutant == 0x9Eu => == 0x9Fu
 * @mutant == 0x76u => == 0x78u
 * @mutant which == 2u => which > 2u
 * @mutant & 0x7Fu => & 0xFFu
 * @mutant 0xE000u => 0xF000u
 * @mutant 0x187u => 0x186u
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(017E00) {
    (void)ref;
    sor3_frame_palette(in->a[0]);
    return true;
}
