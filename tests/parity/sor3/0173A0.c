/*
 * @returns A1 A2 A6
 * @unread D1 $017242 saves it for $017342, which passes it to these four; they set it before they read it, and no caller reads it
 * @unread D4 $017242 saves it for $017342, which passes it to these four; they set it before they read it, and no caller reads it
 * @unread D6 $017242 saves it for $017342, which passes it to these four; they set it before they read it, and no caller reads it
 * @unread A4 $017242 saves it for $017342, which passes it to these four; they set it before they read it, and no caller reads it
 * @unread A5 $017242 saves it for $017342, which passes it to these four; they set it before they read it, and no caller reads it
 * @try FFF814.w=0..7/7 FFF816.w=0..7/7
 * @try FFF814.w=FFFF FFF816.w=3
 * @try FFF814.w=3 FFF816.w=FFFF
 * @try D7.l=0..8 FFF812.w=0..4/4
 * @mutant 0xC2u => 0xC0u
 * @mutant (uint32_t)last; => (uint32_t)last + 1u;
 * @mutant if (upper >= 0) => if (upper > 0)
 * @mutant if (lower >= 0) => if (lower > 0)
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(0173A0) {
    sor3_fill_t fill = {in->a[0], in->a[1], in->a[2], in->a[6], in->d[2], in->d[3]};
    sor3_shape_fill(&fill, (uint16_t)in->d[0], in->d[7]);
    return fill.list == ref->end.a[1] && fill.to == ref->end.a[2] && fill.shape == ref->end.a[6];
}
