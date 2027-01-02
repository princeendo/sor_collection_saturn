/*
 * @try A0+1E.b=0..1 A0+1A.w=4 A0+58.b=0..80/80 A0+9E.w=E600
 * @try A0+1E.b=0 A0+1A.w=2..6/2 A0+9E.w=E600 A0+58.b=FF
 * @try A0+1E.b=1 A0+1A.w=2 A0+9E.w=E600 A0+E.w=20..21
 * @mutant == 2u => == 4u
 * @mutant 0xFFu, 0x80u => 0xFFu, 0u
 * @mutant 0x1Eu); => 0x1Cu);
 * @mutant 0x7Fu, 0u => 0xFFu, 0u
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(0285AC) {
    sor3_part_held_285ac(in->a[0]);
    return true;
}
